/* Building request bodies for the server, per docs/ingest-api-v1-client.md.
 *
 * Two kinds:
 *   - a closed-session object; such lines pile up in the queue on disk
 *     and are then joined into a POST /ingest/v1/sessions batch;
 *   - a heartbeat body with the list of what is being played right now.
 *
 * All of these are pure strings, so they are tested on the host.
 */

#ifndef GOWITHME_RECORD_H
#define GOWITHME_RECORD_H

#include <stdint.h>
#include <stddef.h>

#include "json.h"
#include "isotime.h"
#include "clock.h"

#define GOWITHME_PLATFORM "ps3"

/* One session from the queue fits here, with room for a long title. */
#define GOWITHME_RECORD_MAX 512

/* The heartbeat body. A body cut at the buffer size is no longer JSON, and the server
 * will reject it, so the size is taken for the worst case: the profile name and
 * the game title entirely of control characters, six JSON bytes per byte of
 * value, and the console's name likewise (tests/record_test.c). */
#define GOWITHME_HEARTBEAT_MAX 1792

/* A closed-session object. Required fields per the document: account, title,
 * platform, startedAt, endedAt; titleId is desirable. */
static size_t gowithme_build_session(char *out, size_t out_size,
                                const char *account,
                                const char *title_id, const char *title,
                                const char *started_at, const char *ended_at,
                                uint32_t seconds)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "account", account);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "titleId", title_id);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "title", title);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "startedAt", started_at);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "endedAt", ended_at);
	p = gowithme_lit(p, end, ",\"seconds\":");
	p = gowithme_u64(p, end, seconds);
	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

/* A whole session in a queue line: from the last `{"account":"` to the end.
 *
 * A queue line is one session object. If power was lost in the middle of an append,
 * the fragment stays without a newline, and the next session is appended right
 * after it: `{"account":"A","titleId":"BLES0{"account":"B",…}`. As a whole such a
 * line is not JSON; if it went into a batch, the server would reject all of it, and a rejected
 * batch is dropped from the queue together with a dozen whole sessions.
 *
 * The start of an object cannot occur inside a value: quotes in values
 * are escaped (json.h), so everything from the last such start is a
 * whole session, and before it is a fragment. Returns NULL if there is no whole one. */
static const char *gowithme_queue_line_session(const char *line, size_t len, size_t *out_len)
{
	static const char key[] = "{\"account\":\"";
	const size_t kl = sizeof(key) - 1;

	if(len <= kl || line[len - 1] != '}') return NULL;

	for(size_t i = len - kl; ; i--)
	{
		if(gowithme_strncmp(line + i, key, kl) == 0)
		{
			*out_len = len - i;
			return line + i;
		}
		if(!i) break;
	}

	return NULL;
}

/* Joins queue lines into {"sessions":[...]}: from each line the
 * whole session is taken, fragments are skipped. Returns the number of sessions in the batch. */
static int gowithme_batch_build(const char *lines, size_t lines_len,
                           char *out, size_t out_size, size_t *out_len)
{
	char *p = out;
	const char *end = out + out_size;
	int count = 0;

	p = gowithme_lit(p, end, "{\"sessions\":[");

	const char *line = lines;
	const char *stop = lines + lines_len;

	while(line < stop)
	{
		const char *nl = line;
		while(nl < stop && *nl != '\n') nl++;

		size_t session_len = 0;
		const char *session = gowithme_queue_line_session(line, (size_t)(nl - line), &session_len);

		if(session)
		{
			if(count) p = gowithme_lit(p, end, ",");

			/* The session is already a ready JSON object: copy as is. */
			for(size_t i = 0; i < session_len && p < end - 1; i++) *p++ = session[i];
			*p = 0;
			count++;
		}

		line = nl + 1;
	}

	p = gowithme_lit(p, end, "]}");
	*out_len = (size_t)(p - out);

	return count;
}

/* The heartbeat body. current is empty if nobody is playing, which is intended
 * by the document: it is the sign of "console is on, but no game". system is what
 * is installed on the console (system.h); empty fields are not sent, an empty object neither.
 * consoleId is the anonymous console identifier (console_id.h); an empty one is
 * not sent either. deviceName is the console's name from its settings (system.h):
 * the site shows it next to the console, as for PS5 and Switch; an empty one is
 * not sent. */
static size_t gowithme_build_heartbeat(char *out, size_t out_size,
                                  const char *sent_at,
                                  const char *device_name,
                                  int playing,
                                  const char *account,
                                  const char *title_id, const char *title,
                                  const char *started_at,
                                  const char *firmware, const char *cfw,
                                  const char *console_id)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "sentAt", sent_at);

	if(device_name[0])
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "deviceName", device_name);
	}

	p = gowithme_lit(p, end, ",\"current\":[");

	if(playing)
	{
		p = gowithme_lit(p, end, "{");
		p = gowithme_json_kv(p, end, "account", account);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "titleId", title_id);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "titleName", title);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "startedAt", started_at);
		p = gowithme_lit(p, end, "}");
	}

	p = gowithme_lit(p, end, "]");

	if(firmware[0] || cfw[0])
	{
		p = gowithme_lit(p, end, ",\"system\":{");
		if(firmware[0]) p = gowithme_json_kv(p, end, "firmware", firmware);
		if(firmware[0] && cfw[0]) p = gowithme_lit(p, end, ",");
		if(cfw[0]) p = gowithme_json_kv(p, end, "cfw", cfw);
		p = gowithme_lit(p, end, "}");
	}

	if(console_id[0])
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "consoleId", console_id);
	}

	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

/* The body of POST /ingest/v1/trophies: the full state of one set.
 * Built in three steps, because the trophy list is read from the file
 * one by one and does not lie in memory whole. */
static size_t gowithme_trophies_begin(char *out, size_t out_size,
                                 const char *account, const char *set_id,
                                 const char *title)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "account", account);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "setId", set_id);

	/* We know the title only if the set belongs to the current game: it cannot be taken
	 * from TROPUSR.DAT, and per the document TROPCONF.SFM does not need parsing:
	 * the server enriches the data through PSN by setId. */
	if(title && *title)
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "title", title);
	}

	p = gowithme_lit(p, end, ",\"trophies\":[");
	return (size_t)(p - out);
}

static size_t gowithme_trophies_add(char *out, size_t out_size, size_t len,
                               int first, uint32_t id, const char *earned_at)
{
	char *p = out + len;
	const char *end = out + out_size;

	if(!first) p = gowithme_lit(p, end, ",");

	p = gowithme_lit(p, end, "{\"id\":");
	p = gowithme_u64(p, end, id);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "earnedAt", earned_at);
	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

static size_t gowithme_trophies_end(char *out, size_t out_size, size_t len)
{
	char *p = gowithme_lit(out + len, out + out_size, "]}");
	return (size_t)(p - out);
}

#endif /* GOWITHME_RECORD_H */
