/* Which changed trophy set a cycle sends.
 *
 * Trophies go out only on the XMB (main.c), one set per cycle. A newly linked
 * console has every set to send, and one started straight into a game gives
 * that pass only a few XMB cycles per run: a cursor alone would keep a trophy
 * earned last night behind the whole of that history.
 *
 * So a set written since the marks table was started (trophy_cache.h) goes
 * first, the newest of them: that is what the player has just earned, in this
 * run or in one that ended with the console switched off from the game. The
 * rest go by the cursor, for fairness: a set that failed to send stays
 * unmarked, and without the cursor it would be picked again and again. After
 * such a pick that left no mark the next pick belongs to the cursor, so a set
 * that cannot be read, sent or marked, or two that take turns failing, cannot
 * hold the others back.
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
	int64_t  since;              /* the table's start, by the disk's clock */
	int      allow_news;         /* 0 right after a news pick that left no mark */

	char     news[GOWITHME_TROPHY_SET_ID_MAX];
	int64_t  news_mtime;
	uint32_t news_pos;
	int      news_found;
	uint32_t news_count;         /* how many of the sets fed in were written since */

	char     after[GOWITHME_TROPHY_SET_ID_MAX];   /* the first at or past the cursor */
	uint32_t after_pos;
	int      after_found;
	int      after_news;

	char     before[GOWITHME_TROPHY_SET_ID_MAX];  /* the first before it, for the wrap */
	uint32_t before_pos;
	int      before_found;
	int      before_news;

	int      chosen_news;        /* after the choice: the chosen set was written since, whichever turn took it */
} gowithme_trophy_pick_t;

static void gowithme_trophy_pick_begin(gowithme_trophy_pick_t *p, uint32_t cursor, int64_t since,
                                       int allow_news)
{
	p->cursor = cursor;
	p->since = since;
	p->allow_news = allow_news;
	p->news_found = p->after_found = p->before_found = 0;
	p->after_news = p->before_news = p->chosen_news = 0;
	p->news_mtime = 0;
	p->news_count = 0;
	p->news_pos = p->after_pos = p->before_pos = 0;
	p->news[0] = p->after[0] = p->before[0] = 0;
}

/* One unmarked set, pos its place in the directory. */
static void gowithme_trophy_pick_add(gowithme_trophy_pick_t *p, const char *set_id, uint32_t pos, int64_t mtime)
{
	if(mtime >= p->since)
	{
		p->news_count++;

		if(p->allow_news && (!p->news_found || mtime > p->news_mtime))
		{
			gowithme_copy_str(p->news, sizeof(p->news), set_id);
			p->news_mtime = mtime;
			p->news_pos = pos;
			p->news_found = 1;
		}
	}

	if(pos >= p->cursor)
	{
		if(!p->after_found)
		{
			gowithme_copy_str(p->after, sizeof(p->after), set_id);
			p->after_pos = pos;
			p->after_found = 1;
			p->after_news = mtime >= p->since;
		}
	}
	else if(!p->before_found)
	{
		gowithme_copy_str(p->before, sizeof(p->before), set_id);
		p->before_pos = pos;
		p->before_found = 1;
		p->before_news = mtime >= p->since;
	}
}

/* The set to send, or NULL. *news says whether it went first as news:
 * then the cursor stays where it was; otherwise *next_cursor is past it. With
 * nothing to send *next_cursor is 0, a new round. */
static const char *gowithme_trophy_pick_end(gowithme_trophy_pick_t *p, int *news, uint32_t *next_cursor)
{
	*news = 0;
	*next_cursor = p->cursor;

	if(p->news_found) { *news = 1; p->chosen_news = 1; return p->news; }
	if(p->after_found) { *next_cursor = p->after_pos + 1; p->chosen_news = p->after_news; return p->after; }
	if(p->before_found) { *next_cursor = p->before_pos + 1; p->chosen_news = p->before_news; return p->before; }

	*next_cursor = 0;
	return 0;
}

#endif /* GOWITHME_TROPHY_PICK_H */
