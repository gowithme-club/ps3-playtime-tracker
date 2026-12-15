/* Which changed trophy set a cycle sends.
 *
 * Trophies go out only on the XMB (main.c), one set per cycle, and after every
 * load all sets are sent again, because the marks live in memory. On a console
 * started straight into a game that pass gets only a few XMB cycles per run,
 * so a cursor alone would send the same first sets in directory order run
 * after run, and a trophy just earned in a set late in that order would wait.
 *
 * So a set written during this run (mtime at or after the plugin's start) goes
 * first, the newest of them; the rest go by the cursor, for fairness: a set
 * that failed to send stays unmarked, and without the cursor it would be picked
 * again and again. After a fresh pick that did not end in 200 the next pick
 * belongs to the cursor, so a fresh set that cannot be read or sent, or two
 * that take turns failing, cannot hold the others back.
 *
 * Nothing here touches the disk: the scan feeds every unmarked set in, and the
 * choice is checked by tests/trophy_pick_test.c.
 */

#ifndef GOWITHME_TROPHY_PICK_H
#define GOWITHME_TROPHY_PICK_H

#include <stdint.h>

#include "str.h"
#include "trophy_cache.h"

typedef struct
{
	uint32_t cursor;             /* the cursor's position this round */
	int64_t  started;            /* the plugin's start, by the disk's clock */
	int      allow_fresh;        /* 0 right after a fresh pick that did not end in 200 */

	char     fresh[GOWITHME_TROPHY_SET_ID_MAX];
	int64_t  fresh_mtime;
	uint32_t fresh_pos;
	int      fresh_found;

	char     after[GOWITHME_TROPHY_SET_ID_MAX];   /* the first at or past the cursor */
	uint32_t after_pos;
	int      after_found;

	char     before[GOWITHME_TROPHY_SET_ID_MAX];  /* the first before it, for the wrap */
	uint32_t before_pos;
	int      before_found;
} gowithme_trophy_pick_t;

static void gowithme_trophy_pick_begin(gowithme_trophy_pick_t *p, uint32_t cursor, int64_t started,
                                       int allow_fresh)
{
	p->cursor = cursor;
	p->started = started;
	p->allow_fresh = allow_fresh;
	p->fresh_found = p->after_found = p->before_found = 0;
	p->fresh_mtime = 0;
	p->fresh_pos = p->after_pos = p->before_pos = 0;
	p->fresh[0] = p->after[0] = p->before[0] = 0;
}

/* One unmarked set, pos its place in the directory. */
static void gowithme_trophy_pick_add(gowithme_trophy_pick_t *p, const char *set_id, uint32_t pos, int64_t mtime)
{
	if(p->allow_fresh && mtime >= p->started &&
	   (!p->fresh_found || mtime > p->fresh_mtime))
	{
		gowithme_copy_str(p->fresh, sizeof(p->fresh), set_id);
		p->fresh_mtime = mtime;
		p->fresh_pos = pos;
		p->fresh_found = 1;
	}

	if(pos >= p->cursor)
	{
		if(!p->after_found)
		{
			gowithme_copy_str(p->after, sizeof(p->after), set_id);
			p->after_pos = pos;
			p->after_found = 1;
		}
	}
	else if(!p->before_found)
	{
		gowithme_copy_str(p->before, sizeof(p->before), set_id);
		p->before_pos = pos;
		p->before_found = 1;
	}
}

/* The set to send, or NULL. *fresh says whether it went first as fresh:
 * then the cursor stays where it was; otherwise *next_cursor is past it. With
 * nothing to send *next_cursor is 0, a new round. */
static const char *gowithme_trophy_pick_end(gowithme_trophy_pick_t *p, int *fresh, uint32_t *next_cursor)
{
	*fresh = 0;
	*next_cursor = p->cursor;

	if(p->fresh_found) { *fresh = 1; return p->fresh; }
	if(p->after_found) { *next_cursor = p->after_pos + 1; return p->after; }
	if(p->before_found) { *next_cursor = p->before_pos + 1; return p->before; }

	*next_cursor = 0;
	return 0;
}

#endif /* GOWITHME_TROPHY_PICK_H */
