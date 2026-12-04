/* Host test of offline time.
 *
 * It checks what the change was started for: a session closed without
 * the network is recorded with the raw console clock, and the correction is applied
 * to it later, when it is sent.
 *
 * The key risk here is the epoch. The RTC tick counts from 0001-01-01, and pure
 * arithmetic must give exactly the same values as cellRtc on the console.
 * So the first thing checked is real ticks taken from the TROPUSR.DAT of a
 * live console: their parsing has already been confirmed by both Python and the plugin itself.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST

#include <stdio.h>
#include <string.h>

#include "str.h"
#include "isotime.h"

static int failed = 0;

static void ok(int cond, const char *what)
{
	printf("  %s   %s\n", cond ? "ok  " : "FAIL", what);
	if(!cond) failed = 1;
}

/* Real "tick -> stamp" pairs from the console's trophy file. */
static const struct { unsigned long long tick; const char *iso; } anchors[] = {
	{ 63922512032000000ULL, "2026-08-16T21:20:32Z" },
	{ 63922512742000000ULL, "2026-08-16T21:32:22Z" },
	{ 63922512906000000ULL, "2026-08-16T21:35:06Z" },
	{ 63922512966000000ULL, "2026-08-16T21:36:06Z" },
	{ 63922513099000000ULL, "2026-08-16T21:38:19Z" },
	{ 63922513332000000ULL, "2026-08-16T21:42:12Z" },
};

/* The same as gowithme_batch_fix_times does with a known correction. */
static void fix_times(char *buf, size_t len, long long offset)
{
	gowithme_times_shift(buf, len, offset);
}

int main(void)
{
	char iso[GOWITHME_ISO_LEN];

	printf("RTC tick epoch (real values from the console):\n");
	{
		int all_fwd = 1, all_back = 1;

		for(unsigned i = 0; i < sizeof(anchors) / sizeof(anchors[0]); i++)
		{
			gowithme_iso_from_tick_pure(iso, anchors[i].tick);
			if(strcmp(iso, anchors[i].iso) != 0)
			{
				printf("      tick %llu gave %s, expected %s\n",
				       anchors[i].tick, iso, anchors[i].iso);
				all_fwd = 0;
			}

			if(gowithme_tick_from_iso(anchors[i].iso) != anchors[i].tick)
				all_back = 0;
		}

		ok(all_fwd, "a tick unfolds into the same stamp as on the console");
		ok(all_back, "a stamp folds back into the same tick");
	}

	printf("calendar:\n");
	{
		/* A leap year, end of month, end of year, day rollover. */
		static const struct { unsigned long long tick; const char *iso; } cases[] = {
			{ 63087379200000000ULL, "2000-02-29T00:00:00Z" }, /* leap year   */
			{ 63844847999000000ULL, "2024-02-29T23:59:59Z" }, /* and another */
			{ 63087292800000000ULL, "2000-02-28T00:00:00Z" },
			{ 62135596800000000ULL, "1970-01-01T00:00:00Z" }, /* epoch anchor */
		};
		int good = 1;

		for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); i++)
		{
			gowithme_iso_from_tick_pure(iso, cases[i].tick);
			if(strcmp(iso, cases[i].iso) != 0)
			{
				printf("      %llu gave %s, expected %s\n",
				       cases[i].tick, iso, cases[i].iso);
				good = 0;
			}
		}
		ok(good, "leap dates and the epoch boundary");
	}

	{
		/* A round trip: over a year, hour by hour: all dates must
		 * fold and unfold without loss. */
		int good = 1;
		unsigned long long t = 63922512032000000ULL;

		for(int i = 0; i < 10000; i++)
		{
			gowithme_iso_from_tick_pure(iso, t);
			if(gowithme_tick_from_iso(iso) != t) { good = 0; break; }
			t += 3600ULL * 1000000ULL;
		}
		ok(good, "ten thousand hours in a row fold without loss");
	}

	printf("parsing garbage:\n");
	{
		ok(gowithme_tick_from_iso("2026-08-16 21:20:32Z") == 0, "wrong separator");
		ok(gowithme_tick_from_iso("2026-08-16T21:20:32+") == 0, "no Z at the end");
		ok(gowithme_tick_from_iso("20x6-08-16T21:20:32Z") == 0, "a letter instead of a digit");
		ok(gowithme_tick_from_iso("2026-13-16T21:20:32Z") == 0, "thirteenth month");
		ok(gowithme_tick_from_iso("2026-08-16T24:20:32Z") == 0, "twenty-fourth hour");
	}

	printf("shifting a stamp in place:\n");
	{
		char line[] = "{\"startedAt\":\"2026-08-16T21:20:32Z\"}";

		gowithme_iso_shift(line + 14, -60ULL * 1000000LL);
		ok(strcmp(line, "{\"startedAt\":\"2026-08-16T21:19:32Z\"}") == 0,
		   "a minute ago, the quote stays in place");

		gowithme_iso_shift(line + 14, 60ULL * 1000000LL);
		ok(strcmp(line, "{\"startedAt\":\"2026-08-16T21:20:32Z\"}") == 0,
		   "and back, character for character the same");
	}

	printf("fixing a queue batch:\n");
	{
		/* Two sessions as they lie in queue.jsonl, plus a field that
		 * must not be touched. */
		char buf[] =
			"{\"account\":\"SamplePlayer\",\"titleId\":\"BLES00652\","
			"\"title\":\"Midnight Club\",\"platform\":\"ps3\","
			"\"startedAt\":\"2026-08-16T22:14:18Z\","
			"\"endedAt\":\"2026-08-16T22:20:18Z\",\"seconds\":360}\n"
			"{\"account\":\"SamplePlayer\",\"titleId\":\"BCES00609\","
			"\"title\":\"inFamous\",\"platform\":\"ps3\","
			"\"startedAt\":\"2026-08-16T23:00:00Z\","
			"\"endedAt\":\"2026-08-16T23:01:50Z\",\"seconds\":110}\n";

		const char *want =
			"{\"account\":\"SamplePlayer\",\"titleId\":\"BLES00652\","
			"\"title\":\"Midnight Club\",\"platform\":\"ps3\","
			"\"startedAt\":\"2026-08-16T22:13:18Z\","
			"\"endedAt\":\"2026-08-16T22:19:18Z\",\"seconds\":360}\n"
			"{\"account\":\"SamplePlayer\",\"titleId\":\"BCES00609\","
			"\"title\":\"inFamous\",\"platform\":\"ps3\","
			"\"startedAt\":\"2026-08-16T22:59:00Z\","
			"\"endedAt\":\"2026-08-16T23:00:50Z\",\"seconds\":110}\n";

		fix_times(buf, strlen(buf), -60LL * 1000000LL);
		ok(strcmp(buf, want) == 0, "both sessions shifted, the rest untouched");
	}

	{
		/* No correction: the buffer must stay byte for byte. */
		char buf[]  = "{\"startedAt\":\"2026-08-16T22:14:18Z\",\"seconds\":360}\n";
		char same[] = "{\"startedAt\":\"2026-08-16T22:14:18Z\",\"seconds\":360}\n";

		fix_times(buf, strlen(buf), 0);
		ok(strcmp(buf, same) == 0, "without a correction we touch nothing");
	}

	{
		/* A truncated stamp at the end of the buffer: nothing to shift, and it must not be damaged. */
		char buf[]  = "{\"startedAt\":\"2026-08-16T22:1";
		char same[] = "{\"startedAt\":\"2026-08-16T22:1";

		fix_times(buf, strlen(buf), -60LL * 1000000LL);
		ok(strcmp(buf, same) == 0, "a truncated stamp stays as it is");
	}

	{
		/* Garbage in place of a stamp: not ours to fix. */
		char buf[]  = "{\"endedAt\":\"not-a-date-just-junk!!\",\"seconds\":1}";
		char same[] = "{\"endedAt\":\"not-a-date-just-junk!!\",\"seconds\":1}";

		fix_times(buf, strlen(buf), -60LL * 1000000LL);
		ok(strcmp(buf, same) == 0, "garbage instead of a stamp is left alone");
	}

	printf(failed ? "FAILURES\n" : "all checks passed\n");
	return failed;
}
