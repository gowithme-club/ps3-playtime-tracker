/* Host test of the open-session snapshot.
 *
 * The snapshot is read at boot after a shutdown in the middle of a game, that is,
 * exactly when the write could have been cut off mid-way. A corrupt snapshot
 * must not get into the queue: the server rejects the whole batch, and with it
 * the neighbouring whole sessions.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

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

static int whole(const char *buf) { return gowithme_checkpoint_whole(buf, strlen(buf)); }

int main(void)
{
	printf("a snapshot that was read:\n");

	ok(whole("c" LINE), "with final stamps");
	ok(whole("r" LINE), "with raw stamps");

	{
		char cut[sizeof("c" LINE)];

		strcpy(cut, "c" LINE);
		cut[strlen(cut) - 1] = 0;
		ok(!whole(cut), "no newline: the write was cut off");

		strcpy(cut, "c" LINE);
		cut[40] = 0;
		ok(!whole(cut), "cut in the middle");
	}

	ok(!whole(""), "empty file");
	ok(!whole("x" LINE), "unknown mark");
	ok(!whole(LINE), "line without a mark");
	ok(!whole("c" LINE LINE), "two lines instead of one");

	{
		/* Zeros instead of the tail: this is what a file looks like when space was
		 * allocated for it but the write did not finish. */
		char buf[] = "c{\"account\":\"x\"\0\0\0}\n";
		ok(!gowithme_checkpoint_whole(buf, sizeof(buf) - 1), "zeros in the middle of the line");
	}

	printf("recovered session for its notification:\n");
	{
		char title[64];
		uint32_t seconds = 0;
		ok(gowithme_checkpoint_summary("c" LINE, strlen("c" LINE), title, sizeof(title), &seconds) &&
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
