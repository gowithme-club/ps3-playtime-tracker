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
 * The table is kept on disk too (trophy_upload.h), written only when a mark
 * changes: without it every console start would send every set again. A set
 * changed while the plugin was not running still differs from its mark, so
 * nothing earned then is lost.
 * The file carries a fingerprint of the token: marks made for one linked
 * account are not taken for another.
 *
 * The key is the profile and the set together: the same setId may belong to different profiles,
 * and a shared mark would pass off someone else's set as sent. The mark also
 * remembers the account name the set went under: the server files trophies by
 * that name, so a set sent as one name is not sent as another.
 *
 * A mark that outlives the run must not outlive its reason. A set the server
 * refused is tried again after the next start, and the server can ask for
 * every set again (resyncTrophies): both are flags on the mark.
 */

#ifndef GOWITHME_TROPHY_CACHE_H
#define GOWITHME_TROPHY_CACHE_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

/* Every set of every profile has to fit: one that finds no room is sent again
 * cycle after cycle, for nothing, and collections of a few hundred sets are real.
 * The table takes no more of vsh's memory than a short one would: that is given out
 * by whole pages of 64 KB, and the plugin's data does not fill the one it has. */
#define GOWITHME_TROPHY_CACHE_MAX 384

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

/* The set did not go, or not whole, and asking again in a minute would change
 * nothing: the server answered 400 or 413 or skipped some of its trophies, or
 * the file could not be read to the end or parsed. It is left alone for this run
 * and tried again after the next start, when the server, the clock or the
 * plugin's version may be another. */
#define GOWITHME_MARK_REFUSED 1u

/* The server asked for every set again: the set goes out once more as it is. */
#define GOWITHME_MARK_RESEND  2u

typedef struct
{
	int      user;                          /* console profile number */
	uint32_t account;                       /* gowithme_fingerprint of the name the set went under */
	char     set_id[GOWITHME_TROPHY_SET_ID_MAX];
	uint32_t flags;                         /* GOWITHME_MARK_* */
	uint64_t size;
	int64_t  mtime;
	int64_t  newest;                        /* when the latest trophy the server accepted was earned */
} gowithme_trophy_mark_t;

typedef struct
{
	gowithme_trophy_mark_t marks[GOWITHME_TROPHY_CACHE_MAX];
	uint32_t count;
	uint32_t changes;   /* bumped by every new or changed mark: the scan saves the table then */

	/* When this table was started, by the console's clock in seconds: the console
	 * was linked, or a build that keeps marks ran for the first time. What a set
	 * held before that is history; what was written after is news
	 * (trophy_pick.h), and only trophies earned after it are counted as new
	 * (trophy_upload.h). */
	int64_t  since;
} gowithme_trophy_cache_t;

/* The file: this head, then count marks as they lie in memory. The magic names
 * the layout; a change to gowithme_trophy_mark_t or to the head takes a new one,
 * and an old file is then simply not read. */
#define GOWITHME_TROPHY_STORE_MAGIC 0x47544d32u /* "GTM2" */

typedef struct
{
	uint32_t magic;
	uint32_t token;     /* gowithme_fingerprint of the token the marks were made for */
	uint32_t count;
	uint32_t mark_size; /* sizeof(gowithme_trophy_mark_t) at the time of writing */
	int64_t  since;
} gowithme_trophy_store_head_t;

/* FNV-1a over a string: a fingerprint, not a secret. The token itself is never
 * written next to the trophies, nor is the account name. */
static uint32_t gowithme_fingerprint(const char *text)
{
	uint32_t h = 2166136261u;
	for(; *text; text++) { h ^= (uint8_t)*text; h *= 16777619u; }
	return h;
}

/* Whether a file with this head and this size holds marks for this token. */
static int gowithme_trophy_store_ok(const gowithme_trophy_store_head_t *h, uint32_t token, uint64_t file_size)
{
	return h->magic == GOWITHME_TROPHY_STORE_MAGIC && h->token == token &&
	       h->mark_size == sizeof(gowithme_trophy_mark_t) && h->count <= GOWITHME_TROPHY_CACHE_MAX &&
	       file_size == sizeof(*h) + (uint64_t)h->count * sizeof(gowithme_trophy_mark_t);
}

/* The instance lives right here, not next to the upload: status.h reads it too,
 * to show how many sets are already parsed. */
static gowithme_trophy_cache_t gowithme_trophy_cache;

/* How many sets differ from their marks, as of the last scan: what is still to
 * send. status.h shows it beside the count of marked sets. */
static uint32_t gowithme_trophy_waiting = 0;

static gowithme_trophy_mark_t *gowithme_trophy_cache_find(gowithme_trophy_cache_t *c,
                                                int user, const char *set_id)
{
	for(uint32_t i = 0; i < c->count; i++)
		if(c->marks[i].user == user && !gowithme_strcmp(c->marks[i].set_id, set_id))
			return &c->marks[i];

	return NULL;
}

/* 1 means the set in this same state has already gone under this name, no need
 * to open the file. A refused set counts as seen until the next start. */
static int gowithme_trophy_cache_seen(gowithme_trophy_cache_t *c, int user, uint32_t account,
                                 const char *set_id, uint64_t size, int64_t mtime)
{
	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	return m && m->account == account && !(m->flags & GOWITHME_MARK_RESEND) &&
	       m->size == size && m->mtime == mtime;
}

/* The moment after which a trophy of this set is one the site has not been
 * sent, by the console's clock in seconds: when the latest trophy the server
 * accepted was earned, and never earlier than the table's start. Trophy times
 * are compared with trophy times: the file's mtime is not mixed in. */
static int64_t gowithme_trophy_cache_news_from(gowithme_trophy_cache_t *c, int user, const char *set_id)
{
	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	return m && m->newest > c->since ? m->newest : c->since;
}

/* The server accepted the set with these trophies: newest is when the latest of
 * them was earned. Called after the mark is set; it never moves back, so a
 * console clock set back cannot make old trophies news again. */
static void gowithme_trophy_cache_accepted(gowithme_trophy_cache_t *c, int user, const char *set_id,
                                      int64_t newest)
{
	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	if(!m || newest <= m->newest) return;

	m->newest = newest;
	c->changes++;
}

/* Marks a set as parsed. now is the raw console clock in seconds, the same one
 * in which the file system gives mtime. flags is 0 or GOWITHME_MARK_REFUSED.
 *
 * Returns 1 if the mark was set. 0 means the file is too fresh (we will come back
 * to it later) or the table is full. Fresh means just written;
 * a file with an mtime from the future does not count as such. That happens when the console clock
 * fell behind its own files (reset on a dead battery, manual edit),
 * and without a mark such a set would be parsed and sent every cycle, forever. Overflow does not evict old
 * entries: the extra set just keeps being parsed on every pass, as before
 * the cache appeared, and the sets already marked do not suffer. */
static int gowithme_trophy_cache_mark(gowithme_trophy_cache_t *c, int user, uint32_t account,
                                 const char *set_id, uint64_t size,
                                 int64_t mtime, int64_t now, uint32_t flags)
{
	if(now >= mtime && now - mtime < GOWITHME_TROPHY_SETTLE_SEC) return 0;

	gowithme_trophy_mark_t *m = gowithme_trophy_cache_find(c, user, set_id);

	if(!m)
	{
		if(c->count >= GOWITHME_TROPHY_CACHE_MAX) return 0;

		m = &c->marks[c->count++];
		m->user = user;
		gowithme_copy_str(m->set_id, sizeof(m->set_id), set_id);
		m->newest = 0;
		c->changes++;
	}
	else if(m->size != size || m->mtime != mtime || m->account != account || m->flags != flags) c->changes++;

	m->account = account;
	m->flags = flags;
	m->size = size;
	m->mtime = mtime;

	return 1;
}

/* Forgets the refused sets, so that this run tries them once more.
 * Called on the table just read from disk. Field by field: a struct assignment
 * becomes memcpy, and libc is not linked into the plugin. */
static void gowithme_trophy_cache_drop_refused(gowithme_trophy_cache_t *c)
{
	uint32_t kept = 0;

	for(uint32_t i = 0; i < c->count; i++)
	{
		const gowithme_trophy_mark_t *from = &c->marks[i];
		gowithme_trophy_mark_t *to = &c->marks[kept];

		if(from->flags & GOWITHME_MARK_REFUSED) continue;

		if(kept != i)
		{
			to->user = from->user;
			to->account = from->account;
			gowithme_copy_str(to->set_id, sizeof(to->set_id), from->set_id);
			to->flags = from->flags;
			to->size = from->size;
			to->mtime = from->mtime;
			to->newest = from->newest;
		}
		kept++;
	}

	c->count = kept;
}

/* The server asked for every set again: each marked set goes out once more. */
static void gowithme_trophy_cache_resend_all(gowithme_trophy_cache_t *c)
{
	for(uint32_t i = 0; i < c->count; i++)
	{
		if(c->marks[i].flags & GOWITHME_MARK_RESEND) continue;

		c->marks[i].flags |= GOWITHME_MARK_RESEND;
		c->changes++;
	}
}

#endif /* GOWITHME_TROPHY_CACHE_H */
