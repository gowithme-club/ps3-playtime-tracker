/* Host test of which changed trophy set a cycle sends (trophy_pick.h).
 *
 * A mistake here is quiet: a trophy just earned waits behind the pass every
 * load makes, or one set the server refuses holds back all the others.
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

#define START 1786000000

int main(void)
{
	static gowithme_trophy_pick_t p;
	int fresh;
	uint32_t next;
	const char *got;

	printf("trophy set choice:\n");

	/* The pass after a load: nothing fresh, the cursor goes in directory order. */
	gowithme_trophy_pick_begin(&p, 0, START, 1);
	gowithme_trophy_pick_add(&p, "NPWR00001_00", 0, START - 900);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, START - 50);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("nothing fresh: the first from the cursor", got, "NPWR00001_00");
	check_int("the cursor moves past it", next, 1);
	check_int("not fresh", fresh, 0);

	/* A trophy earned in a game, in a set late in the directory: it goes first. */
	gowithme_trophy_pick_begin(&p, 1, START, 1);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, START - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, START + 600);
	gowithme_trophy_pick_add(&p, "NPWR00031_00", 30, START + 300);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("a set written this run goes first, the newest", got, "NPWR00030_00");
	check_int("fresh", fresh, 1);
	check_int("the cursor stays", next, 1);

	/* Written at the very moment of the start counts as fresh. */
	gowithme_trophy_pick_begin(&p, 0, START, 1);
	gowithme_trophy_pick_add(&p, "NPWR00001_00", 0, START - 1);
	gowithme_trophy_pick_add(&p, "NPWR00009_00", 8, START);
	check("mtime equal to the start is fresh", gowithme_trophy_pick_end(&p, &fresh, &next), "NPWR00009_00");

	/* After a fresh pick that was not sent, the cursor gets the turn, even with
	 * two fresh sets that would otherwise take turns failing. */
	gowithme_trophy_pick_begin(&p, 1, START, 0);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, START - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, START + 600);
	gowithme_trophy_pick_add(&p, "NPWR00031_00", 30, START + 300);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("after a fresh pick that failed, the cursor's turn", got, "NPWR00002_00");
	check_int("not fresh", fresh, 0);
	check_int("then the cursor moves", next, 2);

	/* The cursor's turn may land on a fresh set itself: it then moves on. */
	gowithme_trophy_pick_begin(&p, 3, START, 0);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, START - 50);
	gowithme_trophy_pick_add(&p, "NPWR00030_00", 29, START + 600);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("the cursor goes past a fresh set too", got, "NPWR00030_00");
	check_int("cursor past it", next, 30);

	/* Nothing after the cursor: the round starts over. */
	gowithme_trophy_pick_begin(&p, 5, START, 1);
	gowithme_trophy_pick_add(&p, "NPWR00002_00", 1, START - 50);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("wraps to the first before the cursor", got, "NPWR00002_00");
	check_int("cursor past it", next, 2);

	/* Nothing changed at all. */
	gowithme_trophy_pick_begin(&p, 5, START, 1);
	got = gowithme_trophy_pick_end(&p, &fresh, &next);
	check("nothing to send", got, NULL);
	check_int("a new round", next, 0);

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
