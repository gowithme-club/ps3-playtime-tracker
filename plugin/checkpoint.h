/* Snapshot of the open session on disk.
 *
 * A session goes into the queue only when the game exits to the XMB (session.h).
 * If the console is switched off right from the game, the plugin never sees the
 * transition to the XMB, and a session that lived only in memory was lost entirely.
 * On the server such evenings show only in the live status, which goes out after
 * five minutes of silence: trophies for the evening are there, played time is not.
 *
 * So every poll cycle the open session is written here, as a ready queue
 * line closed "now". A normal close deletes the file. If the file is in place
 * when the plugin loads, the previous run ended in the middle of a game: the line
 * goes into the queue as is, ending at the last snapshot. The loss is at most
 * one poll cycle, and the duration stays measured, not invented.
 *
 * Time. The snapshot always survives a reboot, and if the clock was reset on
 * power loss (a dead CR2032), raw stamps of the previous run have nothing to do
 * with the new run's correction. The mark of the line (record.h) says which they
 * are: final ones need no correction any more, and only a session during which
 * no answer came is left with raw ones.
 *
 * The write goes through a temporary file. The window between deleting the old snapshot and
 * renaming the new one is closed by restore, which reads the temporary file
 * when the main one is missing or broken.
 *
 * Parsing of what was read is separate from file operations and is covered by the host
 * test (tests/checkpoint_test.c).
 */

#ifndef GOWITHME_CHECKPOINT_H
#define GOWITHME_CHECKPOINT_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "record.h"

/* Whether what was read is a whole snapshot: one queue line with its mark and
 * its newline. It is not if power was lost in the middle of the write. */
static int gowithme_checkpoint_whole(const char *buf, size_t len)
{
	if(len < 4) return 0;
	if(buf[0] != GOWITHME_LINE_RAW && buf[0] != GOWITHME_LINE_FINAL) return 0;
	if(buf[1] != '{' || buf[len - 2] != '}' || buf[len - 1] != '\n') return 0;

	for(size_t i = 1; i < len - 1; i++)
		if(buf[i] == '\n' || !buf[i]) return 0;

	return 1;
}

/* The game and the length of a recovered session, for its notification: the
 * line's "title" value, unescaped (json.h escapes only these), and "seconds".
 * Returns 1 if both were found. */
static int gowithme_checkpoint_summary(const char *line, size_t len, char *title, size_t title_size,
                                       uint32_t *seconds)
{
	static const char title_key[] = "\"title\":\"";
	static const char seconds_key[] = "\"seconds\":";
	const size_t tk = sizeof(title_key) - 1, sk = sizeof(seconds_key) - 1;
	const char *end = line + len;
	const char *p = NULL;
	size_t n = 0;

	if(!title_size) return 0;
	title[0] = 0;
	*seconds = 0;

	for(const char *q = line; q + tk <= end; q++)
		if(gowithme_strncmp(q, title_key, tk) == 0) { p = q + tk; break; }
	if(!p) return 0;

	for(; p < end && *p != '"'; p++)
	{
		char c = *p;
		if(c == '\\' && p + 1 < end)
		{
			c = *++p;
			if(c == 'n' || c == 'r' || c == 't') c = ' ';
			else if(c == 'u') { p += 4; c = ' '; }
		}
		if(n + 1 < title_size) title[n++] = c;
	}
	title[n] = 0;
	if(p >= end || !n) return 0;

	const char *s = NULL;
	for(const char *q = line; q + sk <= end; q++)
		if(gowithme_strncmp(q, seconds_key, sk) == 0) { s = q + sk; break; }
	if(!s) return 0;

	uint64_t v = 0;
	int digits = 0;
	for(; s < end && *s >= '0' && *s <= '9' && digits < 10; s++, digits++)
		v = v * 10 + (uint64_t)(*s - '0');
	if(!digits || v > 0xFFFFFFFFULL) return 0;

	*seconds = (uint32_t)v;
	return 1;
}

#ifndef GOWITHME_HOST_TEST

#include <cell/cell_fs.h>

#include "queue.h"

#define GOWITHME_CHECKPOINT_FILE GOWITHME_QUEUE_DIR "/open.jsonl"
#define GOWITHME_CHECKPOINT_TMP  GOWITHME_QUEUE_DIR "/open.tmp"

/* A queue line and spare bytes: a read that fills the buffer
 * completely means "the file is longer than what we write". */
static char gowithme_checkpoint_buf[GOWITHME_RECORD_MAX + 2];

/* The disk did not take a session into the queue, and all there is of it is the
 * snapshot: it is offered to the queue again every cycle, before another snapshot
 * takes its place (session.h). */
static int gowithme_checkpoint_kept = 0;

static void gowithme_checkpoint_clear(void)
{
	cellFsUnlink(GOWITHME_CHECKPOINT_FILE);
	cellFsUnlink(GOWITHME_CHECKPOINT_TMP);
}

/* Writes the whole snapshot. */
static void gowithme_checkpoint_write(const char *buf, size_t len)
{
	int fd;
	uint64_t put = 0;

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777); /* already exists: returns an error, that is fine */

	if(cellFsOpen(GOWITHME_CHECKPOINT_TMP,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return;

	int ret = cellFsWrite(fd, buf, len, &put);
	cellFsClose(fd);

	/* An incomplete snapshot must not displace the previous whole one. */
	if(ret != CELL_FS_SUCCEEDED || put != len)
	{
		cellFsUnlink(GOWITHME_CHECKPOINT_TMP);
		return;
	}

	cellFsUnlink(GOWITHME_CHECKPOINT_FILE);
	cellFsRename(GOWITHME_CHECKPOINT_TMP, GOWITHME_CHECKPOINT_FILE);
}

/* The game and length of the session the last recovery put in the queue, for
 * the notification after a console start (main.c); valid is 0 when the line
 * did not give them. */
static struct
{
	char     title[64];
	uint32_t seconds;
	int      valid;
} gowithme_recovered;

/* Called at load, before the first snapshot of the new run. Also on closing
 * a session during which the clock was set back, and for a snapshot that was
 * kept (session.h). Returns 1 if the session from the snapshot went into the
 * queue. */
static int gowithme_checkpoint_recover(void)
{
	static const char *paths[2] = { GOWITHME_CHECKPOINT_FILE, GOWITHME_CHECKPOINT_TMP };
	int recovered = 0;

	gowithme_checkpoint_kept = 0;
	gowithme_recovered.valid = 0;

	for(int i = 0; i < 2 && !recovered; i++)
	{
		int fd;
		uint64_t got = 0;

		if(cellFsOpen(paths[i], CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
			continue;

		int ret = cellFsRead(fd, gowithme_checkpoint_buf, sizeof(gowithme_checkpoint_buf), &got);
		cellFsClose(fd);

		if(ret != CELL_FS_SUCCEEDED || got >= sizeof(gowithme_checkpoint_buf)) continue;

		if(!gowithme_checkpoint_whole(gowithme_checkpoint_buf, (size_t)got)) continue;

		if(gowithme_queue_append(gowithme_checkpoint_buf, (size_t)got) != 0)
		{
			gowithme_checkpoint_kept = 1;
			return 0;
		}

		recovered = 1;
		gowithme_recovered.valid = gowithme_checkpoint_summary(gowithme_checkpoint_buf, (size_t)got,
		                                                       gowithme_recovered.title,
		                                                       sizeof(gowithme_recovered.title),
		                                                       &gowithme_recovered.seconds);
	}

	gowithme_checkpoint_clear();

	return recovered;
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CHECKPOINT_H */
