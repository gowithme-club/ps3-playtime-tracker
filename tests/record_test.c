/* Host test of building request bodies and formatting time.
 *
 * Checked against the examples in docs/ingest-api-v1-client.md: if the server
 * changes the contract, it must break here, not on the console.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "record.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:      %s\n    expected: %s\n", what, got, want);
	failures++;
}

static void check_int(const char *what, int got, int want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: got %d, expected %d\n", what, got, want);
	failures++;
}

int main(void)
{
	char buf[GOWITHME_RECORD_MAX];
	char iso[GOWITHME_ISO_LEN];

	printf("ISO 8601:\n");

	gowithme_iso_format(iso, 2026, 7, 5, 18, 30, 0);
	check("example from the document", iso, "2026-07-05T18:30:00Z");

	gowithme_iso_format(iso, 2026, 12, 31, 23, 59, 59);
	check("end of the year", iso, "2026-12-31T23:59:59Z");

	gowithme_iso_format(iso, 2026, 1, 2, 3, 4, 5);
	check("single-digit values", iso, "2026-01-02T03:04:05Z");

	printf("session:\n");

	gowithme_build_session(buf, sizeof(buf), "SamplePlayer", "BLES01138", "Demon's Souls",
	                  "2026-07-04T21:00:00Z", "2026-07-04T23:12:30Z", 7950);
	check("example from the document", buf,
	      "{\"account\":\"SamplePlayer\",\"titleId\":\"BLES01138\",\"title\":\"Demon's Souls\","
	      "\"platform\":\"ps3\",\"startedAt\":\"2026-07-04T21:00:00Z\","
	      "\"endedAt\":\"2026-07-04T23:12:30Z\",\"seconds\":7950}");

	/* A real case from our console: Cyrillic and a quote in the title. */
	gowithme_build_session(buf, sizeof(buf), "Player", "BLES00951",
	                  "DRIVER \"Сан-Франциско\"",
	                  "2026-08-16T21:20:03Z", "2026-08-16T21:25:03Z", 300);
	check("Cyrillic and quotes", buf,
	      "{\"account\":\"Player\",\"titleId\":\"BLES00951\","
	      "\"title\":\"DRIVER \\\"Сан-Франциско\\\"\",\"platform\":\"ps3\","
	      "\"startedAt\":\"2026-08-16T21:20:03Z\",\"endedAt\":\"2026-08-16T21:25:03Z\","
	      "\"seconds\":300}");

	/* Another real case, and much more dangerous than a quote: the PS3 wraps a long name
	 * in PARAM.SFO so that it fits on two lines on the XMB, and the title holds
	 * a real 0x0A. A raw line break inside a string is invalid JSON, the server
	 * would answer 400, and we drop the batch on 400: the sessions would vanish silently.
	 * The name is passed as is, normalisation is the server's business. */
	gowithme_build_session(buf, sizeof(buf), "SamplePlayer", "BCES01670",
	                  "Uncharted 3: Drake's Deception™\nGame of the Year",
	                  "2026-08-17T11:48:57Z", "2026-08-17T11:53:57Z", 300);
	check("line break in the game title", buf,
	      "{\"account\":\"SamplePlayer\",\"titleId\":\"BCES01670\","
	      "\"title\":\"Uncharted 3: Drake's Deception™\\nGame of the Year\","
	      "\"platform\":\"ps3\",\"startedAt\":\"2026-08-17T11:48:57Z\","
	      "\"endedAt\":\"2026-08-17T11:53:57Z\",\"seconds\":300}");

	printf("heartbeat:\n");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "", 1, "SamplePlayer",
	                    "BLES01138", "Demon's Souls", "2026-07-05T17:58:11Z", "4.92", "PS3HEN 3.5", "");
	check("in a game", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"current\":[{\"account\":\"SamplePlayer\","
	      "\"titleId\":\"BLES01138\",\"titleName\":\"Demon's Souls\",\"platform\":\"ps3\","
	      "\"startedAt\":\"2026-07-05T17:58:11Z\"}],"
	      "\"system\":{\"firmware\":\"4.92\",\"cfw\":\"PS3HEN 3.5\"}}");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "", 0, "", "", "", "", "4.92", "", "");
	check("nobody is playing, payload not read", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"current\":[],\"system\":{\"firmware\":\"4.92\"}}");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "", 0, "", "", "", "", "", "", "");
	check("nothing read: no system", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"current\":[]}");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "", 0, "", "", "", "",
	                    "4.92", "PS3HEN 3.5.0", "af4d54b7f8800d998d404dd27bd1a21d");
	check("console identifier at the body level", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"current\":[],"
	      "\"system\":{\"firmware\":\"4.92\",\"cfw\":\"PS3HEN 3.5.0\"},"
	      "\"consoleId\":\"af4d54b7f8800d998d404dd27bd1a21d\"}");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "", 0, "", "", "", "",
	                    "", "", "af4d54b7f8800d998d404dd27bd1a21d");
	check("identifier without system", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"current\":[],"
	      "\"consoleId\":\"af4d54b7f8800d998d404dd27bd1a21d\"}");

	gowithme_build_heartbeat(buf, sizeof(buf), "2026-07-05T18:30:05Z", "PS3-123", 0, "", "", "", "",
	                    "4.92", "PS3HEN 3.5.0", "af4d54b7f8800d998d404dd27bd1a21d");
	check("console name after sentAt", buf,
	      "{\"sentAt\":\"2026-07-05T18:30:05Z\",\"deviceName\":\"PS3-123\",\"current\":[],"
	      "\"system\":{\"firmware\":\"4.92\",\"cfw\":\"PS3HEN 3.5.0\"},"
	      "\"consoleId\":\"af4d54b7f8800d998d404dd27bd1a21d\"}");

	/* The worst case by length: the profile name, the game title and the console's name at the full field length
	 * and made entirely of control characters, each of which takes six bytes in JSON.
	 * The body must still close: the server rejects a truncated one. */
	{
		static const char tail[] = ",\"consoleId\":\"af4d54b7f8800d998d404dd27bd1a21d\"}";
		char hb[GOWITHME_HEARTBEAT_MAX];
		char name[64];

		memset(name, 0x01, sizeof(name) - 1);
		name[sizeof(name) - 1] = 0;

		size_t n = gowithme_build_heartbeat(hb, sizeof(hb), "2026-07-05T18:30:05Z", name, 1, name,
		                               "BLES01138", name, "2026-07-05T17:58:11Z",
		                               "4.92000", "PS3HEN 15.15.15 +++++++",
		                               "af4d54b7f8800d998d404dd27bd1a21d");

		if(n > sizeof(tail) - 1 && strcmp(hb + n - (sizeof(tail) - 1), tail) == 0)
			printf("  ok   the longest body is closed (%zu of %zu bytes)\n", n, sizeof(hb));
		else { printf("  FAIL the longest body is truncated: n=%zu\n", n); failures++; }
	}

	printf("batch from the queue:\n");
	{
		static const char whole[] =
			"{\"account\":\"A\",\"titleId\":\"BLES00001\",\"seconds\":60}\n"
			"{\"account\":\"B\",\"titleId\":\"BLES00002\",\"seconds\":90}\n";
		char body[512];
		size_t len = 0;

		int count = gowithme_batch_build(whole, sizeof(whole) - 1, body, sizeof(body), &len);
		check("two whole lines", body,
		      "{\"sessions\":[{\"account\":\"A\",\"titleId\":\"BLES00001\",\"seconds\":60},"
		      "{\"account\":\"B\",\"titleId\":\"BLES00002\",\"seconds\":90}]}");
		if(count != 2) { printf("  FAIL sessions in the batch: %d\n", count); failures++; }

		/* The power went out in the middle of an append: a fragment without a newline, and
		 * the next session lies right behind it. The fragment drops out, both whole
		 * sessions go out. */
		static const char torn[] =
			"{\"account\":\"A\",\"titleId\":\"BLES0"
			"{\"account\":\"B\",\"titleId\":\"BLES00002\",\"seconds\":90}\n"
			"{\"account\":\"C\",\"titleId\":\"BLES00003\",\"seconds\":30}\n";

		count = gowithme_batch_build(torn, sizeof(torn) - 1, body, sizeof(body), &len);
		check("a fragment before a whole session drops out", body,
		      "{\"sessions\":[{\"account\":\"B\",\"titleId\":\"BLES00002\",\"seconds\":90},"
		      "{\"account\":\"C\",\"titleId\":\"BLES00003\",\"seconds\":30}]}");
		if(count != 2) { printf("  FAIL sessions after the fragment: %d\n", count); failures++; }

		/* Quotes in the title are escaped, so the start of an object inside it
		 * is not taken for the start of a session. */
		static const char quoted[] =
			"{\"account\":\"A\",\"title\":\"x {\\\"account\\\":\\\"y\",\"seconds\":5}\n";

		count = gowithme_batch_build(quoted, sizeof(quoted) - 1, body, sizeof(body), &len);
		check("the start of an object inside a title is not the start of a session", body,
		      "{\"sessions\":[{\"account\":\"A\",\"title\":\"x {\\\"account\\\":\\\"y\",\"seconds\":5}]}");

		/* Fragments only: no batch, the caller will discard what it read. */
		static const char junk[] = "{\"account\":\"A\",\"titleId\n\n}garbage\n";

		count = gowithme_batch_build(junk, sizeof(junk) - 1, body, sizeof(body), &len);
		if(count == 0) printf("  ok   fragments only: no sessions\n");
		else { printf("  FAIL sessions built from fragments: %d\n", count); failures++; }
	}

	printf("marks of the queue lines:\n");
	{
#define ROW(account, from, to) "{\"account\":\"" account "\",\"startedAt\":\"" from "\",\"endedAt\":\"" to "\",\"seconds\":60}"
#define EARLY ROW("A", "2006-01-01T10:00:00Z", "2006-01-01T10:01:00Z")
#define RIGHT ROW("A", "2026-12-20T10:00:00Z", "2026-12-20T10:01:00Z")
		const int64_t offset = (int64_t)(gowithme_tick_from_iso("2026-12-20T10:00:00Z") -
		                                 gowithme_tick_from_iso("2006-01-01T10:00:00Z"));
		char body[512];
		size_t len = 0;

		char mixed[] = "c" RIGHT "\nr" EARLY "\nc" RIGHT "\n";
		const size_t mixed_len = sizeof(mixed) - 1;

		check_int("a raw line among final ones is seen", gowithme_lines_final(mixed, mixed_len), 0);
		check_int("once settled they may go back to the disk", gowithme_lines_settle(mixed, mixed_len, offset), 1);
		check("it alone is corrected, the final ones are not touched", mixed, "c" RIGHT "\nc" RIGHT "\nc" RIGHT "\n");
		check_int("then all of them are final", gowithme_lines_final(mixed, mixed_len), 1);
		gowithme_lines_settle(mixed, mixed_len, offset);
		check("and are never corrected twice", mixed, "c" RIGHT "\nc" RIGHT "\nc" RIGHT "\n");

		gowithme_batch_build(mixed, mixed_len, body, sizeof(body), &len);
		check("the server gets no marks", body, "{\"sessions\":[" RIGHT "," RIGHT "," RIGHT "]}");

		/* A queue an earlier version left: lines without marks, raw. */
		char bare[] = EARLY "\nr" EARLY "\n";

		check_int("a line without a mark is raw", gowithme_lines_final(bare, sizeof(bare) - 1), 0);
		check_int("corrected, it must not go back to the disk", gowithme_lines_settle(bare, sizeof(bare) - 1, offset), 0);
		check("but may go to the server", bare, RIGHT "\nc" RIGHT "\n");

		/* A line cut by a power loss, and a whole one right behind it. */
		char torn[] = "c{\"account\":\"A\",\"startedAt\":\"2026-12-2r" EARLY "\nc{\"acc\n";

		check_int("a mark behind a fragment is read", gowithme_lines_settle(torn, sizeof(torn) - 1, offset), 1);
		check("and the fragments stay as they were", torn,
		      "c{\"account\":\"A\",\"startedAt\":\"2026-12-2c" RIGHT "\nc{\"acc\n");

		static const char junk[] = "c{\"account\":\"A\",\"tit\n";
		check_int("lines with no session in them wait for nothing", gowithme_lines_final(junk, sizeof(junk) - 1), 1);
#undef RIGHT
#undef EARLY
#undef ROW
	}

	printf("trophies:\n");
	{
		size_t n = gowithme_trophies_begin(buf, sizeof(buf), "SamplePlayer",
		                              "NPWR00331_00", "DRIVER Сан-Франциско");
		n = gowithme_trophies_add(buf, sizeof(buf), n, 1, 44, "2026-08-16T21:20:32Z");
		n = gowithme_trophies_add(buf, sizeof(buf), n, 0, 1,  "2026-08-16T21:32:22Z");
		gowithme_trophies_end(buf, sizeof(buf), n);

		check("set state", buf,
		      "{\"account\":\"SamplePlayer\",\"platform\":\"ps3\","
		      "\"setId\":\"NPWR00331_00\",\"title\":\"DRIVER Сан-Франциско\","
		      "\"trophies\":[{\"id\":44,\"earnedAt\":\"2026-08-16T21:20:32Z\"},"
		      "{\"id\":1,\"earnedAt\":\"2026-08-16T21:32:22Z\"}]}");
	}
	{
		/* The title is unknown: the field is simply not included. */
		size_t n = gowithme_trophies_begin(buf, sizeof(buf), "Kate", "NPWR00132_00", NULL);
		n = gowithme_trophies_add(buf, sizeof(buf), n, 1, 0, "2026-01-01T00:00:00Z");
		gowithme_trophies_end(buf, sizeof(buf), n);

		check("without a game title", buf,
		      "{\"account\":\"Kate\",\"platform\":\"ps3\",\"setId\":\"NPWR00132_00\","
		      "\"trophies\":[{\"id\":0,\"earnedAt\":\"2026-01-01T00:00:00Z\"}]}");
	}

	/* Overflow: nothing changes beyond the allocated size. */
	{
		enum { LIMIT = 60, GUARD = 8 };
		char small[LIMIT + GUARD];
		memset(small, 0x7F, sizeof(small));

		size_t n = gowithme_build_session(small, LIMIT, "Player", "BLES00951",
		                             "очень длинное название игры на кириллице",
		                             "2026-08-16T21:20:03Z", "2026-08-16T21:25:03Z", 300);

		int guard_ok = 1;
		for(int i = LIMIT; i < LIMIT + GUARD; i++) if(small[i] != 0x7F) guard_ok = 0;

		if(n < LIMIT && guard_ok && small[n] == 0)
			printf("  ok   does not write past the buffer\n");
		else { printf("  FAIL ran past the buffer: n=%zu\n", n); failures++; }
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
