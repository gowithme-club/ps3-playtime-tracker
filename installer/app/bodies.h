/* The bodies of the installer's requests that name the console: the pairing
  * (POST /ingest/v1/pair), the heartbeat it sends while its screen is open and
  * the report a player sends from help (POST /ingest/v1/report).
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

/* The texts files.c puts in a report come to about 40 KiB at most; escaping
  * can make a byte six, so the body has room for every one of them. */
#define GOWITHME_REPORT_TEXT_MAX  (40 * 1024)
#define GOWITHME_REPORT_BODY_MAX  (6 * GOWITHME_REPORT_TEXT_MAX + 2048)

/* The report a player sends from help (POST /ingest/v1/report): the files, and
  * what the installer knows about the console. account and account_id: the
  * profile open on it, as the plugin names it. Empty values are not sent. */
static size_t gowithme_report_body(char *out, size_t size, const char *version,
                                   const report_file_t *files, int count, int plugin_running,
                                   const char *account, const char *account_id,
                                   const char *firmware, const char *cfw)
{
	char *p = out;
	const char *end = out + size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "clientVersion", version);
	p = gowithme_lit(p, end, ",\"files\":[");
	for(int i = 0, written = 0; i < count; i++)
	{
		if(!files[i].text) continue;
		if(written++) p = gowithme_lit(p, end, ",");
		p = gowithme_lit(p, end, "{");
		p = gowithme_json_kv(p, end, "name", files[i].name);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "text", files[i].text);
		p = gowithme_lit(p, end, "}");
	}
	p = gowithme_lit(p, end, "],\"facts\":{\"pluginRunning\":");
	p = gowithme_lit(p, end, plugin_running ? "true" : "false");
	if(account[0])    { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "account", account); }
	if(account_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "accountId", account_id); }
	p = gowithme_body_system(p, end, firmware, cfw);
	p = gowithme_lit(p, end, "}");
	return gowithme_body_end(out, p, end);
}

#endif /* GOWITHME_BODIES_H */
