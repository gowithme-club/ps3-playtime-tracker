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

/* Trophies new to the server, summed over the sets sent since the last summary
 * notification. main.c shows it once nothing is left to send, and clears it. */
static uint32_t gowithme_trophy_new = 0;

/* 1 after a scan that found nothing left to send: the moment for that summary. */
static int gowithme_trophy_idle = 0;

/* Whether new trophies are counted. Not during a pass that started without
 * marks (a newly linked console, the first start of a build that keeps them):
 * the server's firstSeed covers only the account's first request, so the rest
 * of that history would come back as "new". Counting starts once such a pass
 * has sent everything. */
static int gowithme_trophy_counting = 0;


#define GOWITHME_PATH_TROPHIES "/ingest/v1/trophies"

/* A body for a hundred trophies is about four kilobytes, we take a margin. */
#define GOWITHME_TROPHY_BODY_MAX 8192

/* Header with the record table. */
#define GOWITHME_TROPHY_HEAD_MAX (GOWITHME_TROP_HEADER_SIZE + GOWITHME_TROP_MAX_RECORDS * GOWITHME_TROP_RECORD_SIZE)

static char gowithme_trophy_body[GOWITHME_TROPHY_BODY_MAX];

/* The raw console clock in seconds: exactly the one in which the file system gives
 * mtime. The server correction must not be applied here: the file time
 * and the console time are compared, and they lie the same way. */
static int64_t gowithme_fs_now_sec(void)
{
	return (int64_t)(gowithme_tick_raw() / GOWITHME_USEC_PER_SEC) -
	       (int64_t)GOWITHME_DAYS_0001_TO_1970 * (int64_t)GOWITHME_SEC_PER_DAY;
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
 * there is no need to open it again. But on open and read errors it is not
 * set: they are transient, and the set will need re-reading. */
static int gowithme_upload_trophy_set(const gowithme_config_t *cfg, const char *account,
                                 int user, const char *user_dir,
                                 const char *set_id, const char *title)
{
	char path[192];
	uint8_t head[GOWITHME_TROPHY_HEAD_MAX];
	gowithme_trophy_block_t blk;
	int fd;
	uint64_t got = 0, fsize = 0;
	int64_t mtime = 0;

	gowithme_trophy_path(path, sizeof(path), user_dir, set_id);

	if(!gowithme_trophy_stable(path, &fsize, &mtime)) return 0;

	if(cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	if(cellFsRead(fd, head, sizeof(head), &got) != CELL_FS_SUCCEEDED)
	{
		cellFsClose(fd);
		return 0;
	}

	/* Parsing failed: that is a property of the content, not chance:
	 * we mark it, or a broken file would be re-read every cycle. */
	if(!gowithme_trophy_find_block(head, (size_t)got, &blk))
	{
		cellFsClose(fd);
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, set_id, fsize, mtime,
		                      gowithme_fs_now_sec());
		return 0;
	}

	size_t len = gowithme_trophies_begin(gowithme_trophy_body, sizeof(gowithme_trophy_body),
	                                account, set_id, title);
	int count = 0;

	for(uint32_t i = 0; i < blk.count; i++)
	{
		uint8_t entry[GOWITHME_TROP_ENTRY_SIZE];
		uint64_t pos = 0, n = 0;
		uint32_t id;
		uint64_t tick;
		char earned[GOWITHME_ISO_LEN];

		if(cellFsLseek(fd, (int64_t)(blk.offset + (uint64_t)i * GOWITHME_TROP_ENTRY_SIZE),
		               CELL_FS_SEEK_SET, &pos) != CELL_FS_SUCCEEDED) break;

		if(cellFsRead(fd, entry, sizeof(entry), &n) != CELL_FS_SUCCEEDED ||
		   n != sizeof(entry)) break;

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
	}

	cellFsClose(fd);

	if(!count)
	{
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, set_id, fsize, mtime,
		                      gowithme_fs_now_sec());
		return 0;
	}

	len = gowithme_trophies_end(gowithme_trophy_body, sizeof(gowithme_trophy_body), len);

	/* The whole reply: it says how many of these trophies are new to the server.
	 * Production's headers alone are about 1.2 KB (measured 2026-12-15). */
	static char reply[3072];
	size_t reply_len = 0;
	int code = gowithme_http_exchange(cfg, GOWITHME_PATH_TROPHIES, gowithme_trophy_body, len,
	                                  reply, sizeof(reply), &reply_len, 1);

	gowithme_status_trophies(code, set_id);

	if(code == 200 && gowithme_trophy_counting) gowithme_trophy_new += gowithme_reply_trophies_new(reply, reply_len);

	/* The same codes as for the session queue (upload.h): 200 is accepted, retrying 400 and 413
	 * is pointless, the body will not get better. The difference is that here
	 * "drop" means marking the set as parsed: otherwise a set that
	 * the server consistently does not accept would be re-read forever.
	 * The rest (401, 429, 5xx, network) we leave unmarked, and it goes later. */
	if(code == 200 || code == 400 || code == 413)
		gowithme_trophy_cache_mark(&gowithme_trophy_cache, user, set_id, fsize, mtime,
		                      gowithme_fs_now_sec());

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

/* When the plugin started, by the disk's clock: a set written after it is
 * fresh and goes first (trophy_pick.h). Set by main.c after the boot delay. */
static int64_t gowithme_trophy_started = 0;

/* 0 right after a fresh pick that did not end in 200: the next pick is the cursor's (trophy_pick.h). */
static int gowithme_trophy_allow_fresh = 1;

/* A sweep from a clean slate, when the token changed on the fly (main.c). With a new
 * token the server may see a different device, and the "set sent" marks
 * belong to the previous one. */
#define GOWITHME_TROPHY_STORE_FILE GOWITHME_QUEUE_DIR "/trophies.bin"
#define GOWITHME_TROPHY_STORE_TMP  GOWITHME_QUEUE_DIR "/trophies.tmp"

/* The marks saved by an earlier run, if they were made for this token. Read
 * straight into the table: no copy, libc is not linked. Anything wrong with the
 * file leaves the table empty, and the sets are sent again, as before. */
static void gowithme_trophy_store_load(const char *token)
{
	gowithme_trophy_store_head_t head;
	CellFsStat st;
	int fd;
	uint64_t got = 0;

	gowithme_trophy_cache.count = 0;
	if(!token[0] || cellFsStat(GOWITHME_TROPHY_STORE_FILE, &st) != CELL_FS_SUCCEEDED) return;
	if(cellFsOpen(GOWITHME_TROPHY_STORE_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return;

	if(cellFsRead(fd, &head, sizeof(head), &got) == CELL_FS_SUCCEEDED && got == sizeof(head) &&
	   gowithme_trophy_store_ok(&head, gowithme_token_print(token), (uint64_t)st.st_size))
	{
		const uint64_t want = (uint64_t)head.count * sizeof(gowithme_trophy_mark_t);
		got = 0;
		if(!want || (cellFsRead(fd, gowithme_trophy_cache.marks, want, &got) == CELL_FS_SUCCEEDED && got == want))
			gowithme_trophy_cache.count = head.count;
	}

	gowithme_trophy_counting = gowithme_trophy_cache.count > 0;

	cellFsClose(fd);
}

/* Written whole through a temporary file, so a power-off mid-write leaves the
 * previous table, never half of one. */
static void gowithme_trophy_store_save(const char *token)
{
	gowithme_trophy_store_head_t head;
	int fd;
	uint64_t put = 0, put2 = 0;
	const uint64_t body = (uint64_t)gowithme_trophy_cache.count * sizeof(gowithme_trophy_mark_t);

	head.magic = GOWITHME_TROPHY_STORE_MAGIC;
	head.token = gowithme_token_print(token);
	head.count = gowithme_trophy_cache.count;
	head.mark_size = sizeof(gowithme_trophy_mark_t);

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

static void gowithme_trophy_restart(void)
{
	cellFsUnlink(GOWITHME_TROPHY_STORE_FILE);
	gowithme_trophy_cache.count = 0;
	gowithme_trophy_new = 0;
	gowithme_trophy_counting = 0;
	gowithme_trophy_scan_pos = 0;
	gowithme_trophy_retry_wait = 0;
	gowithme_trophy_allow_fresh = 1;
}

/* One pass over the current profile's trophy directory.
 *
 * Each set is checked with one cellFsStat, and exactly one is processed:
 * a set written during this run first, otherwise the first changed one from
 * the cursor (trophy_pick.h). A full parse of four dozen
 * sets is tens of seconds with file-stability checks and requests;
 * doing it all in the poll thread is not allowed, or for that time the plugin
 * would stop noticing a game change. Before, the sweep itself went one set per cycle,
 * so a full round took minutes; now a round of
 * stats goes per cycle, and the expensive part is still one.
 *
 * The profile name is taken here too, from the very directory the
 * trophies are read from. It used to arrive as a snapshot taken once when the
 * plugin loaded, and after a profile switch the plugin read one person's files
 * and signed them with another's name. Meanwhile sessions went under the right
 * name, so on the server a game and the platinum earned in it diverged.
 *
 * Returns 1 if some set was processed.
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

	if(!gowithme_trophy_started) gowithme_trophy_started = gowithme_fs_now_sec();

	gowithme_trophy_idle = 0;

	if(gowithme_trophy_retry_wait) { gowithme_trophy_retry_wait--; return 0; }

	int user = gowithme_current_user_number();
	if(!user) return 0;

	gowithme_user_dir(user_dir, sizeof(user_dir), user);

	/* An explicit name from the config wins, as with sessions (see account.h). */
	if(cfg->account[0])
		gowithme_copy_str(account, sizeof(account), cfg->account);
	else if(!gowithme_read_localusername(user_dir, account, sizeof(account)))
		return 0; /* whose trophies these are is unknown: cannot send */

	char *p = gowithme_lit(dir, dir + sizeof(dir), GOWITHME_HOME_DIR "/");
	p = gowithme_lit(p, dir + sizeof(dir), user_dir);
	gowithme_lit(p, dir + sizeof(dir), "/trophy");

	if(cellFsOpendir(dir, &fd) != CELL_FS_SUCCEEDED) return 0;

	gowithme_trophy_pick_begin(&pick, gowithme_trophy_scan_pos, gowithme_trophy_started, gowithme_trophy_allow_fresh);

	while(cellFsReaddir(fd, &ent, &nread) == CELL_FS_SUCCEEDED && nread)
	{
		CellFsStat st;

		/* Set directories are named NPWR....... */
		if(ent.d_name[0] != 'N' || ent.d_name[1] != 'P' ||
		   ent.d_name[2] != 'W' || ent.d_name[3] != 'R') continue;

		uint32_t pos = index++;

		gowithme_trophy_path(path, sizeof(path), user_dir, ent.d_name);

		if(cellFsStat(path, &st) != CELL_FS_SUCCEEDED) continue;

		if(gowithme_trophy_cache_seen(&gowithme_trophy_cache, user, ent.d_name,
		                         (uint64_t)st.st_size, (int64_t)st.st_mtime))
			continue;

		gowithme_trophy_pick_add(&pick, ent.d_name, pos, (int64_t)st.st_mtime);
		waiting++;
	}

	cellFsClosedir(fd);
	gowithme_trophy_waiting = waiting;

	int fresh = 0;
	uint32_t next_cursor = 0;
	const char *chosen = gowithme_trophy_pick_end(&pick, &fresh, &next_cursor);

	gowithme_trophy_scan_pos = next_cursor;
	if(!chosen) { gowithme_trophy_idle = 1; gowithme_trophy_counting = 1; return 0; }
	gowithme_copy_str(set_id, sizeof(set_id), chosen);

	/* We do not substitute the game title: the match of a set to a game is unknown to us,
	 * and labeling with the current game would mark other sets wrongly. The server
	 * enriches the data through PSN by setId. */
	const uint32_t changes = gowithme_trophy_cache.changes;
	int code = gowithme_upload_trophy_set(cfg, account, user, user_dir, set_id, NULL);

	if(gowithme_trophy_cache.changes != changes) gowithme_trophy_store_save(cfg->token);

	/* 0 means there was nothing to send, it is not a failure. */
	if(code && code != 200) gowithme_trophy_retry_wait = GOWITHME_TROPHY_RETRY_POLLS;

	/* A fresh set that was not sent (unreadable, still being written, refused)
	 * gives the next turn to the cursor, so it cannot hold the others back. */
	gowithme_trophy_allow_fresh = !fresh || code == 200;

	return 1;
}

#endif /* GOWITHME_TROPHY_UPLOAD_H */
