/* Queue of closed sessions on disk.
 *
 * Sessions pile up in a file and go to the server in batches. The console is often switched off
 * with the button and kept offline, so what is unsent must survive both.
 * A line is deleted only after the server confirms.
 *
 * Format: JSON Lines, one closed session per line, appended at the end.
 * On power loss the worst that is lost is the last line.
 *
 * A line starts with a mark: whether its timestamps are already by the server's
 * clock or still by the console's (record.h). Offline there is nowhere to get the
 * correction: it comes with the Date header in the server's response.
 */

#ifndef GOWITHME_QUEUE_H
#define GOWITHME_QUEUE_H

#include <cell/cell_fs.h>
#include <stdint.h>
#include <stddef.h>

#define GOWITHME_QUEUE_DIR  "/dev_hdd0/tmp/gowithme.club"
#define GOWITHME_QUEUE_FILE GOWITHME_QUEUE_DIR "/queue.jsonl"
#define GOWITHME_QUEUE_TMP  GOWITHME_QUEUE_DIR "/queue.tmp"

/* A safeguard against endless growth if the server is unreachable for weeks.
 * 512 KB is about two and a half thousand sessions, that is, years of play:
 * the ceiling can be hit only if sending is broken for good. */
#define GOWITHME_QUEUE_MAX_BYTES (512 * 1024)

/* The chunk used to rewrite the tail of the file. It does not live on the stack. */
#define GOWITHME_QUEUE_CHUNK 4096

static char gowithme_queue_chunk[GOWITHME_QUEUE_CHUNK];

static uint64_t gowithme_queue_size(void)
{
	CellFsStat st;
	if(cellFsStat(GOWITHME_QUEUE_FILE, &st) != CELL_FS_SUCCEEDED) return 0;
	return st.st_size;
}

/* On reaching the ceiling we stop accepting new lines instead of dropping old ones:
 * what has piled up has already survived console shutdowns and deserves delivery
 * more than the next line. Silently: there is nobody to show it to. */
static int gowithme_queue_append(const char *line, size_t len)
{
	int fd;
	uint64_t written = 0;

	if(gowithme_queue_size() + len > GOWITHME_QUEUE_MAX_BYTES) return -1;

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777); /* already exists: returns an error, that is fine */

	if(cellFsOpen(GOWITHME_QUEUE_FILE,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_APPEND,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return -1;

	int ret = cellFsWrite(fd, line, len, &written);
	cellFsClose(fd);

	if(ret != CELL_FS_SUCCEEDED || written != len) return -1;
	return 0;
}

/* Reads the beginning of the queue. Cuts at the last full newline:
 * an unfinished line (for example, after pulling the power) will not go into a batch.
 *
 * A full buffer without a newline is no session, which takes a fraction of it, but a
 * file damaged on the disk: it is given as it is, for upload.h to find nothing in it
 * and drop it. Otherwise nothing behind it would ever be sent. */
static uint64_t gowithme_queue_read(char *buf, size_t size)
{
	int fd;
	uint64_t got = 0;

	if(cellFsOpen(GOWITHME_QUEUE_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return 0;

	int ret = cellFsRead(fd, buf, size - 1, &got);
	cellFsClose(fd);

	if(ret != CELL_FS_SUCCEEDED || got == 0) return 0;

	uint64_t whole = got;
	while(whole && buf[whole - 1] != '\n') whole--;

	if(whole || got < size - 1) got = whole;
	buf[got] = 0;

	return got;
}

/* Puts head, head_len bytes, in place of the first replaced bytes of the queue,
 * keeping everything appended later. The new queue is written to a temporary file
 * so that a power loss in the middle of the operation does not cut up what is not yet sent.
 *
 * The queue is replaced only if the new one was written whole. If it failed (disk
 * full, read error), the queue stays as it was: what was sent will go
 * again and the server will discard it as duplicates, while what is unsent is intact. */
static int gowithme_queue_replace(uint64_t replaced, const char *head, size_t head_len)
{
	int src, dst;
	char *chunk = gowithme_queue_chunk;
	uint64_t pos = 0;
	int whole = 0;

	if(!replaced) return 0;

	if(!head_len && replaced >= gowithme_queue_size())
	{
		/* The temporary file goes first: left alone, at the next load it
		 * would be taken for the queue (gowithme_queue_recover). */
		cellFsUnlink(GOWITHME_QUEUE_TMP);
		cellFsUnlink(GOWITHME_QUEUE_FILE);
		return 0;
	}

	if(cellFsOpen(GOWITHME_QUEUE_FILE, CELL_FS_O_RDONLY, &src, NULL, 0) != CELL_FS_SUCCEEDED)
		return -1;

	if(cellFsLseek(src, (int64_t)replaced, CELL_FS_SEEK_SET, &pos) != CELL_FS_SUCCEEDED)
	{
		cellFsClose(src);
		return -1;
	}

	if(cellFsOpen(GOWITHME_QUEUE_TMP,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &dst, NULL, 0) != CELL_FS_SUCCEEDED)
	{
		cellFsClose(src);
		return -1;
	}

	uint64_t head_put = 0;
	int headed = !head_len || (cellFsWrite(dst, head, head_len, &head_put) == CELL_FS_SUCCEEDED &&
	                           head_put == head_len);

	while(headed)
	{
		uint64_t got = 0, put = 0;

		if(cellFsRead(src, chunk, GOWITHME_QUEUE_CHUNK, &got) != CELL_FS_SUCCEEDED) break;
		if(!got) { whole = 1; break; }
		if(cellFsWrite(dst, chunk, got, &put) != CELL_FS_SUCCEEDED || put != got) break;
	}

	cellFsClose(src);
	cellFsClose(dst);

	if(!whole)
	{
		cellFsUnlink(GOWITHME_QUEUE_TMP);
		return -1;
	}

	cellFsUnlink(GOWITHME_QUEUE_FILE);
	cellFsRename(GOWITHME_QUEUE_TMP, GOWITHME_QUEUE_FILE);

	return 0;
}

/* Drops the first consumed bytes: the server has them. */
static int gowithme_queue_consume(uint64_t consumed)
{
	return gowithme_queue_replace(consumed, NULL, 0);
}

/* At load: a shutdown between deleting the queue and renaming the
 * temporary file leaves only it on disk. By then it has been
 * moved whole (see above), so we put it back. A temporary file next
 * to a live queue is an unfinished copy from a shutdown in the middle of a move;
 * we remove it so that it does not surface later with old sessions. */
static void gowithme_queue_recover(void)
{
	CellFsStat st;

	if(cellFsStat(GOWITHME_QUEUE_FILE, &st) == CELL_FS_SUCCEEDED)
	{
		cellFsUnlink(GOWITHME_QUEUE_TMP);
		return;
	}

	if(cellFsStat(GOWITHME_QUEUE_TMP, &st) != CELL_FS_SUCCEEDED) return;

	cellFsRename(GOWITHME_QUEUE_TMP, GOWITHME_QUEUE_FILE);
}

#endif /* GOWITHME_QUEUE_H */
