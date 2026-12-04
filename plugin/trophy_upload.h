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
#include "record.h"
#include "http.h"
#include "account.h"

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

	int code = gowithme_http_post(cfg, GOWITHME_PATH_TROPHIES, gowithme_trophy_body, len);

	gowithme_status_trophies(code, set_id);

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

/* Pause after a failed send, in poll cycles. A minute, like the retries of
 * the session queue, which go by the heartbeat tick.
 *
 * Without it frequent polling backfires: with the server down or a wrong token
 * the set stays unmarked, is picked again right away, and the plugin hits the server with a
 * request every cycle instead of the former once in half an hour. */
#define GOWITHME_TROPHY_RETRY_POLLS 6

static uint32_t gowithme_trophy_retry_wait = 0;

/* Notifications are enabled only after the first full round.
 *
 * The trophy_cache marks live in memory, so after every plugin load
 * all sets are parsed and sent again, one per cycle. With four
 * dozen sets that is a popup every ten seconds for about seven minutes, and not one
 * of them is about a fresh trophy. Until the end of the first round we stay silent; after that sending
 * a set means it changed, that is, something was earned. */
static int gowithme_trophy_swept = 0;

/* A failure is shown once per series: an unmarked set is tried again
 * once a minute, and with an expired token the popup would go all game session. */
static int gowithme_trophy_failed = 0;

/* A sweep from a clean slate, when the token changed on the fly (main.c). With a new
 * token the server may see a different device, and the "set sent" marks
 * belong to the previous one. Notifications are silent again until the end of the first round. */
static void gowithme_trophy_restart(void)
{
	gowithme_trophy_cache.count = 0;
	gowithme_trophy_scan_pos = 0;
	gowithme_trophy_retry_wait = 0;
	gowithme_trophy_swept = 0;
	gowithme_trophy_failed = 0;
}

/* One pass over the current profile's trophy directory.
 *
 * Each set is checked with one cellFsStat, and exactly one is processed:
 * the first changed one starting from the cursor. A full parse of four dozen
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
	char first_id[GOWITHME_TROPHY_SET_ID_MAX];
	char path[192];
	int fd;
	CellFsDirent ent;
	uint64_t nread = 0;
	uint32_t index = 0;
	uint32_t chosen = 0, first_pos = 0;
	int found = 0, first_found = 0;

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

	set_id[0] = first_id[0] = 0;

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

		/* The first changed one after the cursor is the one we need, we do not look further. */
		if(pos >= gowithme_trophy_scan_pos)
		{
			gowithme_copy_str(set_id, sizeof(set_id), ent.d_name);
			chosen = pos;
			found = 1;
			break;
		}

		/* Before the cursor: remember in case there is nothing after it. */
		if(!first_found)
		{
			gowithme_copy_str(first_id, sizeof(first_id), ent.d_name);
			first_pos = pos;
			first_found = 1;
		}
	}

	cellFsClosedir(fd);

	/* The round ended, nothing new after the cursor: start over. */
	if(!found && first_found)
	{
		gowithme_copy_str(set_id, sizeof(set_id), first_id);
		chosen = first_pos;
		found = 1;
	}

	if(!found)
	{
		gowithme_trophy_scan_pos = 0;

		/* Nothing changed over a whole round: the state has settled,
		 * after this sends may be shown. */
		gowithme_trophy_swept = 1;

		return 0;
	}

	gowithme_trophy_scan_pos = chosen + 1;

	/* We do not substitute the game title: the match of a set to a game is unknown to us,
	 * and labeling with the current game would mark other sets wrongly. The server
	 * enriches the data through PSN by setId. */
	int code = gowithme_upload_trophy_set(cfg, account, user, user_dir, set_id, NULL);

	/* 0 means there was nothing to send, it is not a failure. */
	if(code && code != 200) gowithme_trophy_retry_wait = GOWITHME_TROPHY_RETRY_POLLS;

	/* We show success and the first failure in a series; repeats stay silent. There are no trophy
	 * names in the message and cannot be: TROPUSR.DAT gives numeric
	 * ids, and which game a set belongs to only the server knows. */
	if(gowithme_trophy_swept && code && !(code != 200 && gowithme_trophy_failed))
	{
		char msg[GOWITHME_MSG_MAX];

		gowithme_msg_trophies(msg, sizeof(msg), code);
		show_msg(msg);
	}

	if(code) gowithme_trophy_failed = (code != 200);

	return 1;
}

#endif /* GOWITHME_TROPHY_UPLOAD_H */
