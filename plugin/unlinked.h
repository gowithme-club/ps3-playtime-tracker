/* A console the server has unlinked.
 *
 * It answers 401 to a key it does not know: the console was taken off on the
 * site, or the account deleted, and such a key does not come back. The player
 * hears of it once, for good, and the plugin goes quiet: no notifications, no
 * trophies, no sessions sent, and the key is asked about at a start of the
 * console and once an hour, in case the refusal was a fault of the server's.
 * Sessions still collect in the queue and go once the console is linked again.
 *
 * What stays on the disk is a fingerprint of the refused token, written once the
 * notification has been shown: with it the next start is quiet from the first
 * second, and another token begins anew.
 */

#ifndef GOWITHME_UNLINKED_H
#define GOWITHME_UNLINKED_H

#include <cell/cell_fs.h>
#include <stdint.h>

#include "queue.h"
#include "trophy_cache.h"

#define GOWITHME_UNLINKED_FILE GOWITHME_QUEUE_DIR "/unlinked.bin"

/* Cycles between two questions about a refused key: an hour. */
#define GOWITHME_UNLINKED_ASK_POLLS 60

static int gowithme_unlinked = 0;
static int gowithme_unlinked_told = 0;
static uint32_t gowithme_unlinked_wait = 0;

/* What an earlier run learned of this token. */
static void gowithme_unlinked_load(const char *token)
{
	uint32_t mark = 0;
	uint64_t got = 0;
	int fd;

	gowithme_unlinked = gowithme_unlinked_told = 0;
	gowithme_unlinked_wait = 0;

	if(!token[0] ||
	   cellFsOpen(GOWITHME_UNLINKED_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return;

	if(cellFsRead(fd, &mark, sizeof(mark), &got) == CELL_FS_SUCCEEDED && got == sizeof(mark) &&
	   mark == gowithme_fingerprint(token))
		gowithme_unlinked = gowithme_unlinked_told = 1;

	cellFsClose(fd);
}

/* The player has been told. A write cut short is no mark: they are told again. */
static void gowithme_unlinked_tell(const char *token)
{
	const uint32_t mark = gowithme_fingerprint(token);
	uint64_t put = 0;
	int fd;

	gowithme_unlinked_told = 1;

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777);
	if(cellFsOpen(GOWITHME_UNLINKED_FILE, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return;
	cellFsWrite(fd, &mark, sizeof(mark), &put);
	cellFsClose(fd);
}

/* The code of every answer to a request with the key. */
static void gowithme_unlinked_answer(int code)
{
	if(code == 401)
	{
		gowithme_unlinked = 1;
		gowithme_unlinked_wait = GOWITHME_UNLINKED_ASK_POLLS;
	}
	else if(code == 200 && gowithme_unlinked)
	{
		gowithme_unlinked = gowithme_unlinked_told = 0;
		cellFsUnlink(GOWITHME_UNLINKED_FILE);
	}
}

/* Whether this cycle may send a heartbeat. Called once a cycle. */
static int gowithme_unlinked_may_ask(void)
{
	if(!gowithme_unlinked) return 1;
	if(gowithme_unlinked_wait) gowithme_unlinked_wait--;
	return !gowithme_unlinked_wait;
}

#endif /* GOWITHME_UNLINKED_H */
