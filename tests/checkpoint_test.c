/* Host test of the open-session snapshot.
 *
 * The snapshot is read at boot after a shutdown in the middle of a game, that is,
 * exactly when the write could have been cut off mid-way. A corrupt snapshot
 * must not get into the queue: the server rejects the whole batch, and with it
 * the neighbouring whole sessions. Also checked here is the conversion of the
 * corrected time to the raw time of the new boot: there and back, the stamps
 * must come back byte for byte.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "isotime.h"
#include "checkpoint.h"

static int failures = 0;

static void ok(int cond, const char *what)
{
	printf("  %s   %s\n", cond ? "ok  " : "FAIL", what);
	if(!cond) failures++;
}

#define LINE "{\"account\":\"SamplePlayer\",\"titleId\":\"BLES01393\"," \
             "\"title\":\"ACE COMBAT ASSAULT HORIZON\",\"platform\":\"ps3\"," \
             "\"startedAt\":\"2026-10-11T12:45:53Z\"," \
             "\"endedAt\":\"2026-10-11T15:38:07Z\",\"seconds\":10334}\n"

static size_t parse(const char *buf, char *marker)
{
	return gowithme_checkpoint_parse(buf, strlen(buf), marker);
}

int main(void)
{
	char marker = 0;

	printf("snapshot parsing:\n");
	{
		size_t len = parse("c" LINE, &marker);
		ok(len == strlen(LINE) && marker == 'c', "corrected snapshot: whole line");

		len = parse("r" LINE, &marker);
		ok(len == strlen(LINE) && marker == 'r', "raw snapshot: whole line");
	}

	{
		char cut[sizeof("c" LINE)];

		strcpy(cut, "c" LINE);
		cut[strlen(cut) - 1] = 0;
		ok(!parse(cut, &marker), "no newline: the write was cut off");

		strcpy(cut, "c" LINE);
		cut[40] = 0;
		ok(!parse(cut, &marker), "cut in the middle");
	}

	ok(!parse("", &marker), "empty file");
	ok(!parse("x" LINE, &marker), "unknown marker");
	ok(!parse(LINE, &marker), "line without a marker");
	ok(!parse("c" LINE LINE, &marker), "two lines instead of one");

	{
		/* Zeros instead of the tail: this is what a file looks like when space was
		 * allocated for it but the write did not finish. */
		char buf[] = "c{\"account\":\"x\"\0\0\0}\n";
		ok(!gowithme_checkpoint_parse(buf, sizeof(buf) - 1, &marker), "zeros in the middle of the line");
	}

	printf("time between boots:\n");
	{
		char line[] = LINE;
		const int64_t offset = -90LL * 1000000LL; /* the clock was a minute and a half fast */

		/* Restore: from the corrected time to the raw time of the new boot… */
		gowithme_times_shift(line, strlen(line), -offset);
		ok(strstr(line, "\"startedAt\":\"2026-10-11T12:47:23Z\"") != NULL &&
		   strstr(line, "\"endedAt\":\"2026-10-11T15:39:37Z\"") != NULL,
		     "the raw time of the new boot goes into the queue");
		ok(strstr(line, "\"seconds\":10334}") != NULL, "duration untouched");

		/* …and sending adds the correction back. */
		gowithme_times_shift(line, strlen(line), offset);
		ok(strcmp(line, LINE) == 0, "the server gets the same thing that was in the snapshot");
	}

	printf("recovered session for its notification:\n");
	{
		char title[64];
		uint32_t seconds = 0;
		ok(gowithme_checkpoint_summary(LINE, strlen(LINE), title, sizeof(title), &seconds) &&
		   strcmp(title, "ACE COMBAT ASSAULT HORIZON") == 0 && seconds == 10334, "game and length");

		static const char esc[] = "{\"account\":\"A\",\"titleId\":\"X\",\"title\":\"Say \\\"Hi\\\" \\\\ go\","
		                          "\"platform\":\"ps3\",\"seconds\":60}\n";
		ok(gowithme_checkpoint_summary(esc, strlen(esc), title, sizeof(title), &seconds) &&
		   strcmp(title, "Say \"Hi\" \\ go") == 0, "escaped quotes and backslash come back");

		gowithme_checkpoint_summary(LINE, strlen(LINE), title, 8, &seconds);
		ok(strcmp(title, "ACE COM") == 0, "a long title is cut to the buffer");

		static const char none[] = "{\"account\":\"A\",\"titleId\":\"X\",\"seconds\":60}\n";
		ok(!gowithme_checkpoint_summary(none, strlen(none), title, sizeof(title), &seconds),
		   "no title: no notification");
	}

	printf(failures ? "FAILURES\n" : "session snapshot: OK\n");
	return failures;
}
