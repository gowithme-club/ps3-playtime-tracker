/* Trophy upload: sweeping the profile's sets and sending the state of each.
 *
 * By the document the full state of a set is sent, not a diff: the server
 * diffs it against what it already knows, and resending is safe. So
 * there is no need to keep any local state of "what exactly was sent".
 *
 * But the state "this file is already parsed" is worth keeping: without it every
 * pass opened all of the profile's TROPUSR.DAT files and walked all the blocks in order to
 * send exactly the same thing. The marks live in trophy_cache.h, and a pass over
 * unchanged sets costs one cellFsStat per set.
 *
 * A file is read only when it looks settled: size and modification
 * time matched in two checks in a row. TROPUSR.DAT is written at the moment
 * a trophy is earned, and reading it mid-write is a real risk.
 */

#ifndef GOWITHME_TROPHY_UPLOAD_H
#define GOWITHME_TROPHY_UPLOAD_H

#include <cell/cell_fs.h>
#include <stdint.h>
#include <stddef.h>

#include "trophy.h"
#include "trophy_cache.h"
#include "trophy_pick.h"
#include "record.h"
#include "http.h"
#include "account.h"
#include "reply.h"
#include "upload.h"

/* Trophies the player earned and the site had not seen, summed over the sets
 * sent since the last summary notification. main.c shows it once no set written
 * since the table's start waits to go, and clears it. */
static uint32_t gowithme_trophy_new = 0;

/* 1 after a scan that left no such set waiting: the moment for that summary.
 * The history of a newly linked console, which goes for many cycles more, does
 * not hold it back. */
static int gowithme_trophy_settled = 0;

#define GOWITHME_PATH_TROPHIES "/ingest/v1/trophies"

/* A body for a hundred trophies is about four kilobytes, we take a margin. */
#define GOWITHME_TROPHY_BODY_MAX 8192

/* Header with the record table. */
#define GOWITHME_TROPHY_HEAD_MAX (GOWITHME_TROP_HEADER_SIZE + GOWITHME_TROP_MAX_RECORDS * GOWITHME_TROP_RECORD_SIZE)

static char gowithme_trophy_body[GOWITHME_TROPHY_BODY_MAX];

/* A console tick in seconds since 1970, the scale the file system gives mtime in.
 * The server correction must not be applied here: the file time, a trophy's
 * time and the console time are compared, and they lie the same way. */
static int64_t gowithme_tick_fs_sec(uint64_t tick)
{
	return (int64_t)(tick / GOWITHME_USEC_PER_SEC) -
	       (int64_t)GOWITHME_DAYS_0001_TO_1970 * (int64_t)GOWITHME_SEC_PER_DAY;
}

static int64_t gowithme_fs_now_sec(void)
{
	return gowithme_tick_fs_sec(gowithme_tick_raw());
}

static void gowithme_trophy_path(char *out, size_t out_size, const char *user_dir,
                            const char *set_id)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, GOWITHME_HOME_DIR "/");
	p = gowithme_lit(p, end, user_dir);
	p = gowithme_lit(p, end, "/trophy/");
	p = gowithme_lit(p, end, set_id);
	gowithme_lit(p, end, "/TROPUSR.DAT");
}

/* A file counts as settled if size and mtime did not change between
 * two looks. Returns 1 and fills size/mtime. */
static int gowithme_trophy_stable(const char *path, uint64_t *size, int64_t *mtime)
{
	CellFsStat a, b;

	if(cellFsStat(path, &a) != CELL_FS_SUCCEEDED) return 0;

	sys_timer_sleep(1);

	if(cellFsStat(path, &b) != CELL_FS_SUCCEEDED) return 0;
	if(a.st_size != b.st_size || a.st_mtime != b.st_mtime) return 0;

	*size = b.st_size;
	*mtime = (int64_t)b.st_mtime;
	return 1;
}

/* Sends the state of one set. Returns the HTTP code, 0 if there was
 * nothing to send (no earned trophies or the file cannot be read).
 *
 * The mark is set not only on a successful send but also when there turned out to be
 * nothing to send: the file is parsed in this state, and until it changes
 * there is no need to open it again. But when the file does not open it is not
 * set: that is transient, and the set will need re-reading. A set that was not
 * read, parsed or taken whole is marked as refused: the next start tries it
 * again (trophy_cache.h). */
static int gowithme_upload_trophy_set(const gowithme_config_t *cfg, const char *account,
                                 uint32_t account_print, int user, const char *user_dir,
                                 const char *set_id, const char *title)
{
	char path[192];
	uint8_t head[GOWITHME_TROPHY_HEAD_MAX];
	gowithme_trophy_block_t blk;
	int fd;
	uint64_t got = 0, fsize = 0;
	int64_t mtime = 0;

	/* What the server already has of this set was earned up to news_from; what
	 * was earned later, and not after this very moment, is news. The upper bound
	 * is for a console whose clock runs behind its own history (a dead battery):
	 * without it every old trophy would be "later" than the table's start. */
	const int64_t news_from = gowithme_trophy_cache_news_from(&gowithme_trophy_cache, user, set_id);
	const int64_t news_to = gowithme_fs_now_sec();
	int64_t newest = 0;
	uint32_t recent = 0;

	gowithme_trophy_path(path, sizeof(path), user_dir, set_id);

	if(!gowithme_trophy_stable(path, &fsize, &mtime)) return 0;

	if(cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	if(cellFsRead(fd, head, sizeof(head), &got) != CELL_FS_SUCCEEDED)
	{
		cellFsClose(fd);
		return 0;
	}

	/* Parsing failed: that is a property of the content, not chance:
	 * we mark it, or a broken file would be re-read every cycle. As refused: a
	 * later version may know this content. */
	if(!gowithme_trophy_find_block(head, (size_t)got, &blk))
	{
		cellFsClose(fd);
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, account_print, set_id, fsize, mtime,
		                      gowithme_fs_now_sec(), GOWITHME_MARK_REFUSED);
		return 0;
	}

	size_t len = gowithme_trophies_begin(gowithme_trophy_body, sizeof(gowithme_trophy_body),
	                                account, set_id, title);
	int count = 0, unread = 0;

	for(uint32_t i = 0; i < blk.count; i++)
	{
		uint8_t entry[GOWITHME_TROP_ENTRY_SIZE];
		uint64_t pos = 0, n = 0;
		uint32_t id;
		uint64_t tick;
		char earned[GOWITHME_ISO_LEN];

		if(cellFsLseek(fd, (int64_t)(blk.offset + (uint64_t)i * GOWITHME_TROP_ENTRY_SIZE),
		               CELL_FS_SEEK_SET, &pos) != CELL_FS_SUCCEEDED ||
		   cellFsRead(fd, entry, sizeof(entry), &n) != CELL_FS_SUCCEEDED) { unread = 1; break; }

		/* The file ends here: that is its content, not an error. */
		if(n != sizeof(entry)) break;

		if(!gowithme_trophy_decode(entry, &id, &tick)) continue;

		/* The time is recorded by the console clock, so the same correction
		 * applies to it as to our stamps. */
		gowithme_iso_from_tick(earned, (uint64_t)((int64_t)tick + gowithme_clock_offset));

		/* Does not fit in the buffer: we send what we collected: the server accepts
		 * an incomplete state without harm, and the rest goes on the next pass. */
		if(len + 96 > sizeof(gowithme_trophy_body)) break;

		len = gowithme_trophies_add(gowithme_trophy_body, sizeof(gowithme_trophy_body), len,
		                       count == 0, id, earned);
		count++;

		/* By the console's own clock on both sides, uncorrected. */
		const int64_t when = gowithme_tick_fs_sec(tick);
		if(when > news_from && when <= news_to) recent++;
		if(when > newest && when <= news_to) newest = when;
	}

	cellFsClose(fd);

	/* The disk gave only a part: sent as it is, that part would pass for the
	 * whole set. Not tried again every cycle: a bad sector stalls the disk. */
	if(unread)
	{
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, account_print, set_id, fsize, mtime,
		                      gowithme_fs_now_sec(), GOWITHME_MARK_REFUSED);
		return 0;
	}

	if(!count)
	{
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, account_print, set_id, fsize, mtime,
		                      gowithme_fs_now_sec(), 0);
		return 0;
	}

	len = gowithme_trophies_end(gowithme_trophy_body, sizeof(gowithme_trophy_body), len);

	/* The whole reply: it says how many of these trophies are new to the server.
	 * Production's headers alone are about 1.2 KB (measured 2026-12-15); the
	 * buffer is the session batch's, free between uploads. */
	size_t reply_len = 0;
	int code = gowithme_http_exchange(cfg, GOWITHME_PATH_TROPHIES, gowithme_trophy_body, len,
	                                  gowithme_batch_lines, sizeof(gowithme_batch_lines), &reply_len, NULL);

	gowithme_status_trophies(code, set_id);

	/* New for the summary: new to the server and earned after what it accepted
	 * of this set before, or after the table was started. The server's count
	 * alone would call a newly linked console's history new, and so would a set
	 * sent again under another name or at the server's request. The times are
	 * the console clock's: one set back makes this undercount; one set far
	 * forward while a newly linked console's history is still going counts the
	 * rest of that history. */
	if(code == 200)
	{
		const uint32_t unseen = gowithme_reply_trophies_new(gowithme_batch_lines, reply_len);

		gowithme_trophy_new += unseen < recent ? unseen : recent;
	}

	/* A clock reset by a dead battery: its correction moves trophies earned under
	 * the right clock into the future, and the server skips them (reply.h). */
	const int taken = code == 200 ? gowithme_reply_trophies_taken(gowithme_batch_lines, reply_len) : -1;
	const int whole = code == 200 && (taken < 0 || taken >= count);

	/* The same codes as for the session queue (upload.h): 200 is accepted, retrying 400 and 413
	 * is pointless, the body will not get better. The difference is that here
	 * "drop" means marking the set as refused: otherwise a set that
	 * the server consistently does not accept would be re-read every cycle; the
	 * next start tries it once more (trophy_cache.h).
	 * The rest (401, 429, 5xx, network) we leave unmarked, and it goes later. */
	if(code == 200 || code == 400 || code == 413)
	{
		const int marked = gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, account_print, set_id,
		                                         fsize, mtime, gowithme_fs_now_sec(),
		                                         whole ? 0 : GOWITHME_MARK_REFUSED);

		if(marked && whole)
			gowithme_trophy_cache_accepted(&gowithme_trophy_cache, user, set_id, newest);
	}

	return code;
}

/* Where to continue the sweep from. The cursor is needed not for pace but for
 * fairness: a set that failed to send stays unmarked,
 * and without a cursor it would be picked again and again, while the others would never reach
 * the server at all. */
static uint32_t gowithme_trophy_scan_pos = 0;

/* Pause after a failed send, in poll cycles: one, so a failing set is tried
 * every other minute.
 *
 * Without it frequent polling backfires: with the server down or a wrong token
 * the set stays unmarked, is picked again right away, and the plugin hits the server with a
 * request every cycle instead of the former once in half an hour. */
#define GOWITHME_TROPHY_RETRY_POLLS 1

static uint32_t gowithme_trophy_retry_wait = 0;

/* 0 right after a news pick that left no mark: the next pick is the cursor's (trophy_pick.h). */
static int gowithme_trophy_allow_news = 1;

/* 1 once this run has acted on the server's request to send every set again. */
static int gowithme_trophy_resynced = 0;

#define GOWITHME_TROPHY_STORE_FILE GOWITHME_QUEUE_DIR "/trophies.bin"
#define GOWITHME_TROPHY_STORE_TMP  GOWITHME_QUEUE_DIR "/trophies.tmp"

/* Written whole through a temporary file, so a power-off mid-write leaves the
 * previous table, never half of one. */
static void gowithme_trophy_store_save(const char *token)
{
	gowithme_trophy_store_head_t head;
	int fd;
	uint64_t put = 0, put2 = 0;
	const uint64_t body = (uint64_t)gowithme_trophy_cache.count * sizeof(gowithme_trophy_mark_t);

	head.magic = GOWITHME_TROPHY_STORE_MAGIC;
	head.token = gowithme_fingerprint(token);
	head.count = gowithme_trophy_cache.count;
	head.mark_size = sizeof(gowithme_trophy_mark_t);
	head.since = gowithme_trophy_cache.since;

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777);
	if(cellFsOpen(GOWITHME_TROPHY_STORE_TMP, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return;

	int ok = cellFsWrite(fd, &head, sizeof(head), &put) == CELL_FS_SUCCEEDED && put == sizeof(head);
	if(ok && body) ok = cellFsWrite(fd, gowithme_trophy_cache.marks, body, &put2) == CELL_FS_SUCCEEDED && put2 == body;
	cellFsClose(fd);

	if(!ok) { cellFsUnlink(GOWITHME_TROPHY_STORE_TMP); return; }

	cellFsUnlink(GOWITHME_TROPHY_STORE_FILE);
	cellFsRename(GOWITHME_TROPHY_STORE_TMP, GOWITHME_TROPHY_STORE_FILE);
}

/* The marks saved by an earlier run, if they were made for this token. Read
 * straight into the table: no copy, libc is not linked. Anything wrong with the
 * file starts the table now, and the sets are sent again; that moment is saved
 * at once, so a trophy earned before the first mark is still news after a
 * restart. */
static void gowithme_trophy_store_load(const char *token)
{
	gowithme_trophy_store_head_t head;
	CellFsStat st;
	int fd;
	uint64_t got = 0;
	int loaded = 0;

	gowithme_trophy_cache.count = 0;
	gowithme_trophy_cache.since = gowithme_fs_now_sec();
	if(!token[0]) return;

	/* Power lost between the last two steps of a save: the temporary file is the
	 * table. One cut short is told by its size below. */
	if(cellFsStat(GOWITHME_TROPHY_STORE_FILE, &st) != CELL_FS_SUCCEEDED)
		cellFsRename(GOWITHME_TROPHY_STORE_TMP, GOWITHME_TROPHY_STORE_FILE);

	if(cellFsStat(GOWITHME_TROPHY_STORE_FILE, &st) == CELL_FS_SUCCEEDED &&
	   cellFsOpen(GOWITHME_TROPHY_STORE_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) == CELL_FS_SUCCEEDED)
	{
		if(cellFsRead(fd, &head, sizeof(head), &got) == CELL_FS_SUCCEEDED && got == sizeof(head) &&
		   gowithme_trophy_store_ok(&head, gowithme_fingerprint(token), (uint64_t)st.st_size))
		{
			const uint64_t want = (uint64_t)head.count * sizeof(gowithme_trophy_mark_t);
			got = 0;
			if(!want || (cellFsRead(fd, gowithme_trophy_cache.marks, want, &got) == CELL_FS_SUCCEEDED && got == want))
			{
				gowithme_trophy_cache.count = head.count;
				gowithme_trophy_cache.since = head.since;
				loaded = 1;
			}
		}

		cellFsClose(fd);
	}

	if(loaded) gowithme_trophy_cache_drop_refused(&gowithme_trophy_cache);
	else gowithme_trophy_store_save(token);
}

/* A sweep from the start, when a token was taken up on the fly (main.c). With a
 * new token the server may see a different device, and the "set sent" marks
 * belong to the previous one: the table starts over. The token the saved marks
 * were made for keeps them: the config was only missing when the plugin loaded. */
static void gowithme_trophy_restart(const char *token)
{
	gowithme_trophy_store_load(token);
	gowithme_trophy_new = 0;
	gowithme_trophy_settled = 0;
	gowithme_trophy_scan_pos = 0;
	gowithme_trophy_retry_wait = 0;
	gowithme_trophy_allow_news = 1;
}

/* One pass over the current profile's trophy directory.
 *
 * Each set is checked with one cellFsStat, and at most one is processed:
 * a set written since the table was started first, otherwise the first changed
 * one from the cursor (trophy_pick.h). A full parse of four dozen
 * sets is a minute or more with file-stability checks and requests: how many go
 * in one cycle, and that no game has started before each, is main.c's business.
 *
 * The profile name is taken here too, from the very directory the
 * trophies are read from. It used to arrive as a snapshot taken once when the
 * plugin loaded, and after a profile switch the plugin read one person's files
 * and signed them with another's name. Meanwhile sessions went under the right
 * name, so on the server a game and the platinum earned in it diverged.
 *
 * Returns 1 if a set is done with, sent or with nothing in it to send, and
 * another may follow at once. The marks are left for the caller to save.
 */
static int gowithme_trophy_scan(const gowithme_config_t *cfg)
{
	char dir[128];
	char user_dir[16];
	char account[GOWITHME_ACCOUNT_MAX];
	char set_id[GOWITHME_TROPHY_SET_ID_MAX];
	char path[192];
	int fd;
	CellFsDirent ent;
	uint64_t nread = 0;
	uint32_t index = 0;
	static gowithme_trophy_pick_t pick;
	uint32_t waiting = 0;

	gowithme_trophy_settled = 0;

	/* The server lost or doubts what it has (reply.h): every marked set goes
	 * once more. Once per run: the server drops its request after the first set
	 * it accepts, and the flags on the marks carry the rest across a restart. */
	if(gowithme_resync_asked && !gowithme_trophy_resynced)
	{
		const uint32_t before = gowithme_trophy_cache.changes;

		gowithme_trophy_resynced = 1;
		gowithme_trophy_cache_resend_all(&gowithme_trophy_cache);

		/* Before the first set goes, not after the last (main.c): the server
		 * will not ask twice. */
		if(gowithme_trophy_cache.changes != before) gowithme_trophy_store_save(cfg->token);
	}

	if(gowithme_trophy_retry_wait) { gowithme_trophy_retry_wait--; return 0; }

	int user = gowithme_current_user_number();
	if(!user) return 0;

	gowithme_user_dir(user_dir, sizeof(user_dir), user);

	/* An explicit name from the config wins, as with sessions (see account.h). */
	if(cfg->account[0])
		gowithme_copy_str(account, sizeof(account), cfg->account);
	else if(!gowithme_read_localusername(user_dir, account, sizeof(account)))
		return 0; /* whose trophies these are is unknown: cannot send */

	const uint32_t account_print = gowithme_fingerprint(account);

	char *p = gowithme_lit(dir, dir + sizeof(dir), GOWITHME_HOME_DIR "/");
	p = gowithme_lit(p, dir + sizeof(dir), user_dir);
	gowithme_lit(p, dir + sizeof(dir), "/trophy");

	if(cellFsOpendir(dir, &fd) != CELL_FS_SUCCEEDED) return 0;

	gowithme_trophy_pick_begin(&pick, gowithme_trophy_scan_pos, gowithme_trophy_cache.since,
	                           gowithme_trophy_allow_news);

	while(cellFsReaddir(fd, &ent, &nread) == CELL_FS_SUCCEEDED && nread)
	{
		CellFsStat st;

		/* Set directories are named NPWR....... */
		if(ent.d_name[0] != 'N' || ent.d_name[1] != 'P' ||
		   ent.d_name[2] != 'W' || ent.d_name[3] != 'R') continue;

		uint32_t pos = index++;

		gowithme_trophy_path(path, sizeof(path), user_dir, ent.d_name);

		if(cellFsStat(path, &st) != CELL_FS_SUCCEEDED) continue;

		if(gowithme_trophy_cache_seen(&gowithme_trophy_cache, user, account_print, ent.d_name,
		                         (uint64_t)st.st_size, (int64_t)st.st_mtime))
			continue;

		gowithme_trophy_pick_add(&pick, ent.d_name, pos, (int64_t)st.st_mtime);
		waiting++;
	}

	cellFsClosedir(fd);
	gowithme_trophy_waiting = waiting;

	int news = 0;
	uint32_t next_cursor = 0;
	const char *chosen = gowithme_trophy_pick_end(&pick, &news, &next_cursor);
	uint32_t news_left = pick.news_count;

	gowithme_trophy_scan_pos = next_cursor;
	if(!chosen) { gowithme_trophy_settled = 1; return 0; }
	gowithme_copy_str(set_id, sizeof(set_id), chosen);

	/* We do not substitute the game title: the match of a set to a game is unknown to us,
	 * and labeling with the current game would mark other sets wrongly. The server
	 * enriches the data through PSN by setId. */
	const uint32_t changes = gowithme_trophy_cache.changes;
	int code = gowithme_upload_trophy_set(cfg, account, account_print, user, user_dir, set_id, NULL);
	const int marked = gowithme_trophy_cache.changes != changes;

	if(marked) gowithme_trophy_waiting--;

	/* 0 means there was nothing to send, it is not a failure. */
	if(code && code != 200) gowithme_trophy_retry_wait = GOWITHME_TROPHY_RETRY_POLLS;

	/* A news set that left no mark (unreadable, still being written, not sent,
	 * no room in the table) gives the next turn to the cursor, so it cannot
	 * hold the others back. */
	gowithme_trophy_allow_news = !news || marked;

	/* The chosen set no longer waits if it went or was marked, whichever turn
	 * picked it. */
	if(pick.chosen_news && (code == 200 || marked) && news_left) news_left--;
	gowithme_trophy_settled = news_left == 0;

	return marked && !gowithme_trophy_retry_wait;
}

#endif /* GOWITHME_TROPHY_UPLOAD_H */
