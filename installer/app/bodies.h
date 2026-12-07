/* The bodies of the installer's two requests that name the console: the pairing
  * (POST /ingest/v1/pair) and the heartbeat it sends while its screen is open.
  * Pure functions, so tests/bodies_test.c checks them on the workstation.
 *
  * Contract: the server's docs/ingest-api-v1-client.md.
 */

#ifndef GOWITHME_BODIES_H
#define GOWITHME_BODIES_H

#include <stddef.h>

#include "json.h"
#include "files.h"

/* Room for a body naming every profile a console can hold, each name escaped
  * at its longest. */
#define GOWITHME_PAIR_BODY_MAX       1024
#define GOWITHME_CONSOLE_BODY_MAX    (2048 + CONSOLE_PROFILES_MAX * (CONSOLE_PROFILE_ID_MAX + 6 * CONSOLE_PROFILE_NAME_MAX))

/* The length written, or 0 when the body did not fit: a cut body is not JSON.
  * The writers stop short of the end (json.h), so a body that came close to it
  * may have been cut. */
static size_t gowithme_body_end(char *out, char *p, const char *end)
{
	p = gowithme_lit(p, end, "}");
	return p < end - 8 ? (size_t)(p - out) : 0;
}

static char *gowithme_body_system(char *p, const char *end, const char *firmware, const char *cfw)
{
	if(!firmware[0] && !cfw[0]) return p;
	p = gowithme_lit(p, end, ",\"system\":{");
	if(firmware[0]) p = gowithme_json_kv(p, end, "firmware", firmware);
	if(firmware[0] && cfw[0]) p = gowithme_lit(p, end, ",");
	if(cfw[0]) p = gowithme_json_kv(p, end, "cfw", cfw);
	return gowithme_lit(p, end, "}");
}

/* device: the console's name from its settings; profile: the profile open on it,
  * which the site gives to whoever enters the code. Empty values are not sent. */
static size_t gowithme_pair_body(char *out, size_t size, const char *device, const char *profile,
                                 const char *console_id, const char *firmware, const char *cfw)
{
	char *p = out;
	const char *end = out + size;

	p = gowithme_lit(p, end, "{\"platform\":\"ps3\"");
	if(device[0])     { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "device", device); }
	if(profile[0])    { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "profile", profile); }
	if(console_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "consoleId", console_id); }
	p = gowithme_body_system(p, end, firmware, cfw);
	return gowithme_body_end(out, p, end);
}

/* As the plugin's own heartbeat with nobody playing (plugin/record.h): the server
  * keeps the system a heartbeat names and forgets it when one names none.
  * account and account_id: the profile open on the console. profiles: every
  * profile the console has, by the same names, so the site lists them all and
  * gives the owner theirs before anything is played; count < 0 sends no list
  * (the config fixes one name for every profile, which no id stands for). */
static size_t gowithme_console_body(char *out, size_t size, const char *account, const char *account_id,
                                    const console_profile_t *profiles, int count,
                                    const char *console_id, const char *firmware, const char *cfw)
{
	char *p = out;
	const char *end = out + size;

	p = gowithme_lit(p, end, "{\"current\":[]");
	p = gowithme_body_system(p, end, firmware, cfw);
	if(console_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "consoleId", console_id); }
	if(account[0])
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "foregroundAccount", account);
		if(account_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "foregroundProfileId", account_id); }
		p = gowithme_lit(p, end, ",\"profileCodeWanted\":true");
	}
	if(count >= 0)
	{
		p = gowithme_lit(p, end, ",\"profiles\":[");
		for(int i = 0; i < count; i++)
		{
			if(i) p = gowithme_lit(p, end, ",");
			p = gowithme_lit(p, end, "\"");
			p = gowithme_json_str(p, end, profiles[i].id);
			p = gowithme_lit(p, end, "\"");
		}
		p = gowithme_lit(p, end, "],\"profileNames\":{");
		for(int i = 0; i < count; i++)
		{
			if(i) p = gowithme_lit(p, end, ",");
			p = gowithme_json_kv(p, end, profiles[i].id, profiles[i].name);
		}
		p = gowithme_lit(p, end, "}");
	}
	return gowithme_body_end(out, p, end);
}

#endif /* GOWITHME_BODIES_H */
