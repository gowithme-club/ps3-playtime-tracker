/* Marks of trophy sets already parsed.
 *
 * Before, every pass opened TROPUSR.DAT of all sets and walked all the blocks:
 * for a profile with twelve sets that is 622 reads of 112 bytes, only to
 * send exactly the same thing as half an hour ago. A set with not a single earned
 * trophy was parsed whole and not sent at all.
 *
 * A mark is a (size, mtime) pair at the moment of the last full parse. If it matches
 * what cellFsStat shows, the file was not touched and there is nothing to open.
 * We do not introduce our own "this trophy is uploaded" flag: the state of a set is sent whole
 * and the server diffs it (see trophy_upload.h), while marks on every trophy
 * would require storing and reconciling state for every
 * "set + number" pair, saving nothing on parsing the file.
 *
 * Lives in memory only. After a plugin reload the table is empty, and the startup
 * pass parses all sets again: it is meant to be full anyway, to pick up
 * trophies earned while the plugin was not running.
 *
 * The key is the profile and the set together: the same setId may belong to different profiles,
 * and a shared mark would pass off someone else's set as sent.
 */

#ifndef GOWITHME_TROPHY_CACHE_H
#define GOWITHME_TROPHY_CACHE_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

/* A margin for several profiles, but so that the table stays small
 * next to the body buffer (8 KB). */
#define GOWITHME_TROPHY_CACHE_MAX 128

/* We set a mark only if the file was not touched for this many seconds.
 *
 * mtime on the PS3 is accurate to a second, and the size need not change. So
 * a trophy earned in the same second in which we finished reading the file would give exactly the same
 * (size, mtime) pair, and the set would be considered sent forever.
 * A fresh file is simply not marked: we re-read it on the next cycle. The cost is
 * one extra parse, but the gap is closed entirely. */
#define GOWITHME_TROPHY_SETTLE_SEC 2

/* "NPWR00331_00" is twelve characters, the rest is margin. */
#define GOWITHME_TROPHY_SET_ID_MAX 20

typedef struct
{
	int      user;                          /* console profile number */
	char     set_id[GOWITHME_TROPHY_SET_ID_MAX];
	uint64_t size;
	int64_t  mtime;
} gowithme_trophy_mark_t;

typedef struct
{
	gowithme_trophy_mark_t marks[GOWITHME_TROPHY_CACHE_MAX];
	uint32_t count;
} gowithme_trophy_cache_t;

/* The instance lives right here, not next to the upload: status.h reads it too,
 * to show how many sets are already parsed. */
static gowithme_trophy_cache_t gowithme_trophy_cache;

static gowithme_trophy_mark_t *gowithme_trophy_cache_find(gowithme_trophy_cache_t *c,
                                                int user, const char *set_id)
{
	for(uint32_t i = 0; i < c->count; i++)
		if(c->marks[i].user == user && !gowithme_strcmp(c->marks[i].set_id, set_id))
			return &c->marks[i];

	return NULL;
}

/* 1 means the set in this same state is already parsed, no need to open the file. */
static int gowithme_trophy_cache_seen(gowithme_trophy_cache_t *c, int user,
                                 const char *set_id, uint64_t size, int64_t mtime)
{
	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	return m && m->size == size && m->mtime == mtime;
}

/* Marks a set as parsed. now is the raw console clock in seconds, the same one
 * in which the file system gives mtime.
 *
 * Returns 1 if the mark was set. 0 means the file is too fresh (we will come back
 * to it later) or the table is full. Fresh means just written;
 * a file with an mtime from the future does not count as such. That happens when the console clock
 * fell behind its own files (reset on a dead battery, manual edit),
 * and without a mark such a set would be parsed and sent every cycle, forever. Overflow does not evict old
 * entries: the extra set just keeps being parsed on every pass, as before
 * the cache appeared, and the sets already marked do not suffer. */
static int gowithme_trophy_cache_mark(gowithme_trophy_cache_t *c, int user,
                                 const char *set_id, uint64_t size,
                                 int64_t mtime, int64_t now)
{
	if(now >= mtime && now - mtime < GOWITHME_TROPHY_SETTLE_SEC) return 0;

	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	if(!m)
	{
		if(c->count >= GOWITHME_TROPHY_CACHE_MAX) return 0;

		m = &c->marks[c->count++];
		m->user = user;
		gowithme_copy_str(m->set_id, sizeof(m->set_id), set_id);
	}

	m->size = size;
	m->mtime = mtime;

	return 1;
}

#endif /* GOWITHME_TROPHY_CACHE_H */
