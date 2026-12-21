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

/* The account name the sets go under, as its fingerprint. */
#define ME    gowithme_fingerprint("Player")

int main(void)
{
	static gowithme_trophy_cache_t c;

	printf("marks for trophy sets:\n");

	check("a new set is not marked",
	      gowithme_trophy_cache_seen(&c, 5, ME, "NPWR00331_00", 12128, OLD), 0);

	check("the mark was set",
	      gowithme_trophy_cache_mark(&c, 5, ME, "NPWR00331_00", 12128, OLD, NOW, 0), 1);

	check("a marked set is skipped",
	      gowithme_trophy_cache_seen(&c, 5, ME, "NPWR00331_00", 12128, OLD), 1);

	/* A new trophy was unlocked: the file was rewritten, the mtime is newer. */
	check("a changed mtime cancels the mark",
	      gowithme_trophy_cache_seen(&c, 5, ME, "NPWR00331_00", 12128, OLD + 5), 0);

	/* The size on live files has a life of its own and does not always change,
	 * but if it changed, it is a different file too. */
	check("a changed size cancels the mark",
	      gowithme_trophy_cache_seen(&c, 5, ME, "NPWR00331_00", 12160, OLD), 0);

	/* The same setId under another profile is a different file: a shared mark would pass
	 * someone else's set off as sent. */
	check("the same setId under another profile is not marked",
	      gowithme_trophy_cache_seen(&c, 4, ME, "NPWR00331_00", 12128, OLD), 0);

	gowithme_trophy_cache_mark(&c, 4, ME, "NPWR00331_00", 999, OLD, NOW, 0);
	check("profiles are not mixed up",
	      gowithme_trophy_cache_seen(&c, 5, ME, "NPWR00331_00", 12128, OLD), 1);

	/* The main point. The mtime is accurate to a second: a prize unlocked in the same
	 * second in which we finished reading the file would leave the same pair
	 * (size, mtime), and the set would never be re-read. */
	{
		static gowithme_trophy_cache_t fresh;

		check("a file from the same second is not marked",
		      gowithme_trophy_cache_mark(&fresh, 5, ME, "NPWR01216_00", 12960, NOW, NOW, 0), 0);

		check("and so it will be re-read",
		      gowithme_trophy_cache_seen(&fresh, 5, ME, "NPWR01216_00", 12960, NOW), 0);

		check("at the edge of the settling time it is not marked yet",
		      gowithme_trophy_cache_mark(&fresh, 5, ME, "NPWR01216_00", 12960,
		                            NOW - GOWITHME_TROPHY_SETTLE_SEC + 1, NOW, 0), 0);

		check("a settled one is marked",
		      gowithme_trophy_cache_mark(&fresh, 5, ME, "NPWR01216_00", 12960,
		                            NOW - GOWITHME_TROPHY_SETTLE_SEC, NOW, 0), 1);
	}

	/* The console clock lags behind its own files (a dead battery): an mtime from
	 * the future is not "just written". Without a mark the set would be parsed and
	 * sent every cycle while the console is on. */
	{
		static gowithme_trophy_cache_t behind;

		check("a file from the future is marked",
		      gowithme_trophy_cache_mark(&behind, 5, ME, "NPWR00331_00", 12128, NOW + 3600, NOW, 0), 1);
		check("and is no longer parsed",
		      gowithme_trophy_cache_seen(&behind, 5, ME, "NPWR00331_00", 12128, NOW + 3600), 1);
	}

	/* A repeated mark updates the entry rather than adding a second one. */
	{
		static gowithme_trophy_cache_t reuse;

		gowithme_trophy_cache_mark(&reuse, 5, ME, "NPWR00180_00", 12848, OLD, NOW, 0);
		gowithme_trophy_cache_mark(&reuse, 5, ME, "NPWR00180_00", 12848, OLD + 5, NOW, 0);

		check("the entry was updated, not duplicated", (int)reuse.count, 1);
		check("the mark is now on the new state",
		      gowithme_trophy_cache_seen(&reuse, 5, ME, "NPWR00180_00", 12848, OLD + 5), 1);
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

			gowithme_trophy_cache_mark(&full, 5, ME, id, 100 + (uint64_t)i, OLD, NOW, 0);
		}

		check("the table is full", (int)full.count, GOWITHME_TROPHY_CACHE_MAX);

		check("beyond capacity no mark is set",
		      gowithme_trophy_cache_mark(&full, 5, ME, "NPWR9999_00", 1, OLD, NOW, 0), 0);

		check("and such a set will be parsed every round",
		      gowithme_trophy_cache_seen(&full, 5, ME, "NPWR9999_00", 1, OLD), 0);

		check("the ones already marked did not suffer",
		      gowithme_trophy_cache_seen(&full, 5, ME, "NPWR0000_00", 100, OLD), 1);

		/* The space is gone, but nobody prevents updating existing entries. */
		check("an existing entry is updated even on a full table",
		      gowithme_trophy_cache_mark(&full, 5, ME, "NPWR0000_00", 200, OLD, NOW, 0), 1);
	}

	/* Saving: a mark that changes asks for a save, one that does not, does not. */
	{
		static gowithme_trophy_cache_t c;
		uint32_t before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		check("a new mark asks for a save", c.changes != before, 1);
		before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		check("the same mark again does not", c.changes == before, 1);
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 140, OLD + 60, NOW + 60, 0);
		check("a moved mark does", c.changes != before, 1);
	}

	/* The file is read only for the token it was written for, whole. */
	{
		gowithme_trophy_store_head_t h;
		const uint32_t mine = gowithme_fingerprint("token-a");
		h.magic = GOWITHME_TROPHY_STORE_MAGIC; h.token = mine; h.count = 3;
		h.mark_size = sizeof(gowithme_trophy_mark_t); h.since = OLD;
		const uint64_t size = sizeof(h) + 3 * sizeof(gowithme_trophy_mark_t);

		check("own token, whole file: read", gowithme_trophy_store_ok(&h, mine, size), 1);
		check("another token: marks of another account are not taken",
		      gowithme_trophy_store_ok(&h, gowithme_fingerprint("token-b"), size), 0);
		check("a cut file is not read", gowithme_trophy_store_ok(&h, mine, size - 1), 0);
		h.mark_size = sizeof(gowithme_trophy_mark_t) + 8;
		check("another layout is not read", gowithme_trophy_store_ok(&h, mine, size), 0);
		h.mark_size = sizeof(gowithme_trophy_mark_t); h.count = GOWITHME_TROPHY_CACHE_MAX + 1;
		check("more marks than the table holds is not read",
		      gowithme_trophy_store_ok(&h, mine, sizeof(h) + (uint64_t)h.count * sizeof(gowithme_trophy_mark_t)), 0);
	}

	/* The server files trophies by the account name: a set sent under one name
	 * has not been sent under another. */
	{
		static gowithme_trophy_cache_t c;
		const uint32_t other = gowithme_fingerprint("Alex");

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		check("another account name: not sent yet", gowithme_trophy_cache_seen(&c, 1, other, "NPWR00001_00", 100, OLD), 0);

		uint32_t before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, other, "NPWR00001_00", 100, OLD, NOW, 0);
		check("the mark moves to the new name, in place", (int)c.count, 1);
		check("and asks for a save", c.changes != before, 1);
		check("sent under the new name", gowithme_trophy_cache_seen(&c, 1, other, "NPWR00001_00", 100, OLD), 1);
		check("no longer under the old one", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00001_00", 100, OLD), 0);
	}

	/* A set the server refused is left alone for this run and tried again after
	 * the next start. */
	{
		static gowithme_trophy_cache_t c;

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00002_00", 200, OLD, NOW, GOWITHME_MARK_REFUSED);
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00003_00", 300, OLD, NOW, 0);
		check("a refused set is not sent again in this run",
		      gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00002_00", 200, OLD), 1);

		gowithme_trophy_cache_drop_refused(&c);
		check("after a start the refused mark is gone", (int)c.count, 2);
		check("so the set is tried again", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00002_00", 200, OLD), 0);
		check("the accepted ones stay: the first", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00001_00", 100, OLD), 1);
		check("the accepted ones stay: the one moved up", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00003_00", 300, OLD), 1);

		uint32_t before = c.changes;
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, GOWITHME_MARK_REFUSED);
		check("a mark that turns refused asks for a save", c.changes != before, 1);
	}

	/* The server asked for every set again. */
	{
		static gowithme_trophy_cache_t c;

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		gowithme_trophy_cache_mark(&c, 2, ME, "NPWR00001_00", 500, OLD, NOW, 0);

		uint32_t before = c.changes;
		gowithme_trophy_cache_resend_all(&c);
		check("every set goes again", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00001_00", 100, OLD) +
		      gowithme_trophy_cache_seen(&c, 2, ME, "NPWR00001_00", 500, OLD), 0);
		check("and the table is saved", c.changes != before, 1);

		before = c.changes;
		gowithme_trophy_cache_resend_all(&c);
		check("asked twice: nothing more to save", c.changes == before, 1);

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		check("a set that went is done", gowithme_trophy_cache_seen(&c, 1, ME, "NPWR00001_00", 100, OLD), 1);
		check("the other still waits", gowithme_trophy_cache_seen(&c, 2, ME, "NPWR00001_00", 500, OLD), 0);
	}

	/* From when a trophy of a set is news for the summary. */
	{
		static gowithme_trophy_cache_t c;
		const int64_t start = OLD - 1000;

		c.since = start;
		check("no mark: since the table was started",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start, 1);

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD, NOW, 0);
		check("marked with nothing accepted yet: still since the start",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start, 1);

		uint32_t before = c.changes;
		gowithme_trophy_cache_accepted(&c, 1, "NPWR00001_00", start + 500);
		check("accepted: since its latest trophy",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start + 500, 1);
		check("and the table is saved", c.changes != before, 1);

		gowithme_trophy_cache_accepted(&c, 1, "NPWR00001_00", start + 100);
		check("the clock was set back: it does not move back",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start + 500, 1);

		gowithme_trophy_cache_resend_all(&c);
		check("sent again at the server's request: what it accepted is still not news",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start + 500, 1);

		gowithme_trophy_cache_mark(&c, 1, gowithme_fingerprint("Alex"), "NPWR00001_00", 100, OLD, NOW, 0);
		check("sent again under another name: the same",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start + 500, 1);

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00002_00", 100, OLD, NOW, 0);
		gowithme_trophy_cache_accepted(&c, 1, "NPWR00002_00", start - 5000);
		check("history older than the start: since the start",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00002_00") == start, 1);

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00001_00", 100, OLD + 9, NOW, GOWITHME_MARK_REFUSED);
		check("a refused state does not move it",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00001_00") == start + 500, 1);

		gowithme_trophy_cache_accepted(&c, 1, "NPWR09999_00", start + 900);
		check("no mark (the table was full): nothing to move",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR09999_00") == start, 1);

		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00003_00", 100, OLD, NOW, GOWITHME_MARK_REFUSED);
		gowithme_trophy_cache_mark(&c, 1, ME, "NPWR00004_00", 100, OLD, NOW, 0);
		gowithme_trophy_cache_accepted(&c, 1, "NPWR00004_00", start + 700);
		gowithme_trophy_cache_drop_refused(&c);
		check("what was accepted survives the refused marks' removal",
		      gowithme_trophy_cache_news_from(&c, 1, "NPWR00004_00") == start + 700, 1);
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
