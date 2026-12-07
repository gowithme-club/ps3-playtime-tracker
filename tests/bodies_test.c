/* Host test of the installer's pairing and heartbeat bodies (installer/app/bodies.h).
 *
 * Checked against docs/ingest-api-v1-client.md: the profile open at pairing
 * and every profile of the console, by the console's id for each, are what
 * lets the site give the owner their profile before anything is played.
 *
 *   make test-host
 */

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "bodies.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:      %s\n    expected: %s\n", what, got, want);
	failures++;
}

static void check_true(const char *what, int ok)
{
	printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
	if(!ok) failures++;
}

int main(void)
{
	static char buf[GOWITHME_CONSOLE_BODY_MAX];
	console_profile_t profiles[CONSOLE_PROFILES_MAX];

	printf("pairing:\n");

	gowithme_pair_body(buf, GOWITHME_PAIR_BODY_MAX, "PS3-Living", "SamplePlayer",
	                   "0123456789abcdef0123456789abcdef", "4.93", "PS3HEN 3.6.0");
	check("names the profile open on the console", buf,
	      "{\"platform\":\"ps3\",\"device\":\"PS3-Living\",\"profile\":\"SamplePlayer\","
	      "\"consoleId\":\"0123456789abcdef0123456789abcdef\","
	      "\"system\":{\"firmware\":\"4.93\",\"cfw\":\"PS3HEN 3.6.0\"}}");

	gowithme_pair_body(buf, GOWITHME_PAIR_BODY_MAX, "", "", "", "", "");
	check("leaves out what it does not know", buf, "{\"platform\":\"ps3\"}");

	gowithme_pair_body(buf, GOWITHME_PAIR_BODY_MAX, "Box", "Игрок \"1\"", "", "", "");
	check("escapes a profile name", buf,
	      "{\"platform\":\"ps3\",\"device\":\"Box\",\"profile\":\"Игрок \\\"1\\\"\"}");

	printf("heartbeat:\n");

	snprintf(profiles[0].id, sizeof(profiles[0].id), "00000001");
	snprintf(profiles[0].name, sizeof(profiles[0].name), "SamplePlayer");
	snprintf(profiles[1].id, sizeof(profiles[1].id), "00000002");
	snprintf(profiles[1].name, sizeof(profiles[1].name), "Brother");

	gowithme_console_body(buf, sizeof(buf), "SamplePlayer", "00000001", profiles, 2,
	                      "0123456789abcdef0123456789abcdef", "4.93", "PS3HEN 3.6.0");
	check("lists every profile by id and name", buf,
	      "{\"current\":[],\"system\":{\"firmware\":\"4.93\",\"cfw\":\"PS3HEN 3.6.0\"},"
	      "\"consoleId\":\"0123456789abcdef0123456789abcdef\","
	      "\"foregroundAccount\":\"SamplePlayer\",\"foregroundProfileId\":\"00000001\","
	      "\"profileCodeWanted\":true,"
	      "\"profiles\":[\"00000001\",\"00000002\"],"
	      "\"profileNames\":{\"00000001\":\"SamplePlayer\",\"00000002\":\"Brother\"}}");

	gowithme_console_body(buf, sizeof(buf), "Fixed", "", profiles, -1, "", "", "");
	check("a name fixed by the config sends no ids and no list", buf,
	      "{\"current\":[],\"foregroundAccount\":\"Fixed\",\"profileCodeWanted\":true}");

	gowithme_console_body(buf, sizeof(buf), "", "", profiles, 0, "", "", "");
	check("a console with no profiles says so", buf,
	      "{\"current\":[],\"profiles\":[],\"profileNames\":{}}");

	printf("size:\n");

	for(int i = 0; i < CONSOLE_PROFILES_MAX; i++)
	{
		snprintf(profiles[i].id, sizeof(profiles[i].id), "%08d", i + 1);
		memset(profiles[i].name, '"', sizeof(profiles[i].name) - 1);
		profiles[i].name[sizeof(profiles[i].name) - 1] = 0;
	}
	size_t full = gowithme_console_body(buf, sizeof(buf), profiles[0].name, "00000001", profiles,
	                                    CONSOLE_PROFILES_MAX, "0123456789abcdef0123456789abcdef",
	                                    "4.93", "PS3HEN 3.6.0");
	check_true("every profile at its longest fits", full > 0 && buf[full - 1] == '}');
	check_true("a body that cannot fit is refused, not cut",
	           gowithme_console_body(buf, 256, "", "", profiles, CONSOLE_PROFILES_MAX, "", "", "") == 0);

	if(failures) { printf("bodies: %d FAILED\n", failures); return 1; }
	printf("bodies: OK\n");
	return 0;
}
