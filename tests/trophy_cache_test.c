/* Host test of the marks for already-parsed trophy sets.
 *
 * A mistake here is not loud: a set silently stops being re-read, and an unlocked
 * trophy never goes out, with no error in the log and no retry. So
 * it checks not only "matches: skip" but also every case where
 * the mark must not be set.
 */

#define GOWITHME_HOST_TEST 1

#include <stdio.h>

#include "trophy_cache.h"

static int failures = 0;

static void check(const char *what, int got, int want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: got %d, expected %d\n", what, got, want);
	failures++;
}

/* The "now" time for the marks: a file counts as settled if it is older than
 * GOWITHME_TROPHY_SETTLE_SEC. We take a distant past. */
#define NOW   1786000000
#define OLD   (NOW - 60)

int main(void)
{
	static gowithme_trophy_cache_t c;

	printf("marks for trophy sets:\n");

	check("a new set is not marked",
	      gowithme_trophy_cache_seen(&c, 5, "NPWR00331_00", 12128, OLD), 0);

	check("the mark was set",
	      gowithme_trophy_cache_mark(&c, 5, "NPWR00331_00", 12128, OLD, NOW), 1);

	check("a marked set is skipped",
	      gowithme_trophy_cache_seen(&c, 5, "NPWR00331_00", 12128, OLD), 1);

	/* A new trophy was unlocked: the file was rewritten, the mtime is newer. */
	check("a changed mtime cancels the mark",
	      gowithme_trophy_cache_seen(&c, 5, "NPWR00331_00", 12128, OLD + 5), 0);

	/* The size on live files has a life of its own and does not always change,
	 * but if it changed, it is a different file too. */
	check("a changed size cancels the mark",
	      gowithme_trophy_cache_seen(&c, 5, "NPWR00331_00", 12160, OLD), 0);

	/* The same setId under another profile is a different file: a shared mark would pass
	 * someone else's set off as sent. */
	check("the same setId under another profile is not marked",
	      gowithme_trophy_cache_seen(&c, 4, "NPWR00331_00", 12128, OLD), 0);

	gowithme_trophy_cache_mark(&c, 4, "NPWR00331_00", 999, OLD, NOW);
	check("profiles are not mixed up",
	      gowithme_trophy_cache_seen(&c, 5, "NPWR00331_00", 12128, OLD), 1);

	/* The main point. The mtime is accurate to a second: a prize unlocked in the same
	 * second in which we finished reading the file would leave the same pair
	 * (size, mtime), and the set would never be re-read. */
	{
		static gowithme_trophy_cache_t fresh;

		check("a file from the same second is not marked",
		      gowithme_trophy_cache_mark(&fresh, 5, "NPWR01216_00", 12960, NOW, NOW), 0);

		check("and so it will be re-read",
		      gowithme_trophy_cache_seen(&fresh, 5, "NPWR01216_00", 12960, NOW), 0);

		check("at the edge of the settling time it is not marked yet",
		      gowithme_trophy_cache_mark(&fresh, 5, "NPWR01216_00", 12960,
		                            NOW - GOWITHME_TROPHY_SETTLE_SEC + 1, NOW), 0);

		check("a settled one is marked",
		      gowithme_trophy_cache_mark(&fresh, 5, "NPWR01216_00", 12960,
		                            NOW - GOWITHME_TROPHY_SETTLE_SEC, NOW), 1);
	}

	/* The console clock lags behind its own files (a dead battery): an mtime from
	 * the future is not "just written". Without a mark the set would be parsed and
	 * sent every cycle while the console is on. */
	{
		static gowithme_trophy_cache_t behind;

		check("a file from the future is marked",
		      gowithme_trophy_cache_mark(&behind, 5, "NPWR00331_00", 12128, NOW + 3600, NOW), 1);
		check("and is no longer parsed",
		      gowithme_trophy_cache_seen(&behind, 5, "NPWR00331_00", 12128, NOW + 3600), 1);
	}

	/* A repeated mark updates the entry rather than adding a second one. */
	{
		static gowithme_trophy_cache_t reuse;

		gowithme_trophy_cache_mark(&reuse, 5, "NPWR00180_00", 12848, OLD, NOW);
		gowithme_trophy_cache_mark(&reuse, 5, "NPWR00180_00", 12848, OLD + 5, NOW);

		check("the entry was updated, not duplicated", (int)reuse.count, 1);
		check("the mark is now on the new state",
		      gowithme_trophy_cache_seen(&reuse, 5, "NPWR00180_00", 12848, OLD + 5), 1);
	}

	/* Overflow: the extra sets will simply keep being parsed every round,
	 * but the ones already marked must not suffer from it. */
	{
		static gowithme_trophy_cache_t full;
		char id[GOWITHME_TROPHY_SET_ID_MAX];

		for(int i = 0; i < GOWITHME_TROPHY_CACHE_MAX; i++)
		{
			/* NPWR<four digits>_00, like the real ones. */
			gowithme_copy_str(id, sizeof(id), "NPWR0000_00");
			id[4] = (char)('0' + (i / 100) % 10);
			id[5] = (char)('0' + (i / 10) % 10);
			id[6] = (char)('0' + i % 10);

			gowithme_trophy_cache_mark(&full, 5, id, 100 + (uint64_t)i, OLD, NOW);
		}

		check("the table is full", (int)full.count, GOWITHME_TROPHY_CACHE_MAX);

		check("beyond capacity no mark is set",
		      gowithme_trophy_cache_mark(&full, 5, "NPWR9999_00", 1, OLD, NOW), 0);

		check("and such a set will be parsed every round",
		      gowithme_trophy_cache_seen(&full, 5, "NPWR9999_00", 1, OLD), 0);

		check("the ones already marked did not suffer",
		      gowithme_trophy_cache_seen(&full, 5, "NPWR0000_00", 100, OLD), 1);

		/* The space is gone, but nobody prevents updating existing entries. */
		check("an existing entry is updated even on a full table",
		      gowithme_trophy_cache_mark(&full, 5, "NPWR0000_00", 200, OLD, NOW), 1);
	}

	/* Saving: a mark that changes asks for a save, one that does not, does not. */
	{
		static gowithme_trophy_cache_t c;
		uint32_t before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, "NPWR00001_00", 100, OLD, NOW);
		check("a new mark asks for a save", c.changes != before, 1);
		before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, "NPWR00001_00", 100, OLD, NOW);
		check("the same mark again does not", c.changes == before, 1);
		gowithme_trophy_cache_mark(&c, 1, "NPWR00001_00", 140, OLD + 60, NOW + 60);
		check("a moved mark does", c.changes != before, 1);
	}

	/* The file is read only for the token it was written for, whole. */
	{
		gowithme_trophy_store_head_t h;
		const uint32_t mine = gowithme_token_print("token-a");
		h.magic = GOWITHME_TROPHY_STORE_MAGIC; h.token = mine; h.count = 3;
		h.mark_size = sizeof(gowithme_trophy_mark_t);
		const uint64_t size = sizeof(h) + 3 * sizeof(gowithme_trophy_mark_t);

		check("own token, whole file: read", gowithme_trophy_store_ok(&h, mine, size), 1);
		check("another token: marks of another account are not taken",
		      gowithme_trophy_store_ok(&h, gowithme_token_print("token-b"), size), 0);
		check("a cut file is not read", gowithme_trophy_store_ok(&h, mine, size - 1), 0);
		h.mark_size = sizeof(gowithme_trophy_mark_t) + 8;
		check("another layout is not read", gowithme_trophy_store_ok(&h, mine, size), 0);
		h.mark_size = sizeof(gowithme_trophy_mark_t); h.count = GOWITHME_TROPHY_CACHE_MAX + 1;
		check("more marks than the table holds is not read",
		      gowithme_trophy_store_ok(&h, mine, sizeof(h) + (uint64_t)h.count * sizeof(gowithme_trophy_mark_t)), 0);
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
