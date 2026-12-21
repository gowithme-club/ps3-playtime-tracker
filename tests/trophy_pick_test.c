/* Host test of which changed trophy set a cycle sends (trophy_pick.h).
 *
 * A mistake here is quiet: a trophy just earned waits behind a newly linked
 * console's history, or one set the server refuses holds back all the others.
 */

#define GOWITHME_HOST_TEST 1

#include <stdio.h>
#include <string.h>

#include "trophy_pick.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if((!got && !want) || (got && want && strcmp(got, want) == 0)) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got %s, expected %s\n", what, got ? got : "none", want ? want : "none");
	failures++;
}

static void check_int(const char *what, long got, long want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got %ld, expected %ld\n", what, got, want);
	failures++;
}

/* When the marks table was started: the console was linked. */
#define SINCE 1786000000

int main(void)
{
	static gowithme_trophy_pick_t p;
	int news;
	uint32_t next;
	const char *got;

	printf("trophy set choice:\n");

	/* A newly linked console: all of it history, the cursor goes in directory order. */
	gowithme_trophy_pick_begin(&p, 0, SINCE, 1);
	gowithme_trophy_pick_add(&p, "NPWR00001_00", 0, SINCE - 900);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, SINCE - 50);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("history only: the first from the cursor", got, "NPWR00001_00");
	check_int("the cursor moves past it", next, 1);
	check_int("not news", news, 0);
	check_int("no news waits", p.news_count, 0);
	check_int("the chosen set is history", p.chosen_news, 0);

	/* A trophy earned since, in a set late in the directory: it goes first,
	 * whether it was earned in this run or before the console was switched off. */
	gowithme_trophy_pick_begin(&p, 1, SINCE, 1);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, SINCE - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, SINCE + 600);
	gowithme_trophy_pick_add(&p, "NPWR00031_00", 30, SINCE + 300);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("a set written since goes first, the newest", got, "NPWR00030_00");
	check_int("news", news, 1);
	check_int("the cursor stays", next, 1);
	check_int("two sets of news wait", p.news_count, 2);
	check_int("the chosen set is news", p.chosen_news, 1);

	/* Written at the very moment of the start counts as news. */
	gowithme_trophy_pick_begin(&p, 0, SINCE, 1);
	gowithme_trophy_pick_add(&p, "NPWR00001_00", 0, SINCE - 1);
	gowithme_trophy_pick_add(&p, "NPWR00009_00", 8, SINCE);
	check("mtime equal to the start is news", gowithme_trophy_pick_end(&p, &news, &next), "NPWR00009_00");

	/* After a news pick that left no mark, the cursor gets the turn, even with
	 * two such sets that would otherwise take turns failing. */
	gowithme_trophy_pick_begin(&p, 1, SINCE, 0);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, SINCE - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, SINCE + 600);
	gowithme_trophy_pick_add(&p, "NPWR00031_00", 30, SINCE + 300);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("after a news pick that failed, the cursor's turn", got, "NPWR00002_00");
	check_int("not picked as news", news, 0);
	check_int("then the cursor moves", next, 2);
	check_int("the news still waits", p.news_count, 2);
	check_int("the chosen set is history", p.chosen_news, 0);

	/* The cursor's turn may land on a news set itself: it then moves on. */
	gowithme_trophy_pick_begin(&p, 3, SINCE, 0);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, SINCE - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, SINCE + 600);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("the cursor goes past a news set too", got, "NPWR00030_00");
	check_int("cursor past it", next, 30);
	check_int("and it is known to be news", p.chosen_news, 1);

	/* Nothing after the cursor: the round starts over. */
	gowithme_trophy_pick_begin(&p, 5, SINCE, 1);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, SINCE - 50);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("wraps to the first before the cursor", got, "NPWR00002_00");
	check_int("cursor past it", next, 2);

	/* Nothing changed at all. */
	gowithme_trophy_pick_begin(&p, 5, SINCE, 1);
	got = gowithme_trophy_pick_end(&p, &news, &next);
	check("nothing to send", got, NULL);
	check_int("a new round", next, 0);

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
