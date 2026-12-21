/* Server response to POST /ingest/v1/sessions: the total for the game, for the notification.
 *
 * The server answers line by line and for each newly recorded session sends
 * totalSeconds: how much the person has played this game in total, already including this
 * session (docs/ingest-api-v1.md in the server repository):
 *
 *   {"accepted":1,"duplicates":0,"rejected":[],"sessionsWatermark":"…",
 *    "sessions":[{"titleId":"…","titleName":"…","startedAt":"…",
 *                 "endedAt":"…","seconds":2820,"totalSeconds":43200}]}
 *
 * There is no JSON parsing here: two numbers and one reason are needed, and they are found by
 * field names.
 * Such a name cannot occur inside a game title: quotes in values
 * are escaped.
 *
 * A 200 response does not yet mean "recorded": the server accepts and rejects lines
 * one by one, and it does not count a utility such as a homebrew store as a game. So
 * for a batch of one session the fate of that session (accepted, rejected) is taken from here too.
 *
 * The total is taken only when the response is unambiguous: exactly one session was accepted and
 * there is one totalSeconds in the response. Otherwise it is unclear whose number it is, and the notification
 * goes without a total. The body arrives in chunks (Transfer-Encoding: chunked), and
 * if a chunk boundary fell in the middle of a number, the digits are followed by neither a comma nor
 * a brace: we do not take such a number either.
 *
 * Pure strings, covered by a host test (tests/reply_test.c).
 */

#ifndef GOWITHME_REPLY_H
#define GOWITHME_REPLY_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

/* The next occurrence of key in [p, end) or NULL. */
static const char *gowithme_reply_find(const char *p, const char *end, const char *key)
{
	size_t n = gowithme_strlen(key);

	for(; p + n <= end; p++)
		if(gowithme_strncmp(p, key, n) == 0) return p;

	return NULL;
}

/* An integer right after p. Returns 1 and the number if the digits are followed by what
 * ends a value in JSON; 0 if there are no digits (null) or the number is cut off. */
static int gowithme_reply_number(const char *p, const char *end, uint64_t *out)
{
	uint64_t v = 0;
	int digits = 0;

	while(p < end && *p == ' ') p++;

	for(; p < end && *p >= '0' && *p <= '9' && digits < 18; p++, digits++)
		v = v * 10 + (uint64_t)(*p - '0');

	if(!digits || p >= end || (*p != ',' && *p != '}')) return 0;

	*out = v;
	return 1;
}

/* What the server did with the batch's single session. A 200 response by itself does not
 * mean "recorded": lines are accepted and rejected one by one. */
#define GOWITHME_REPLY_UNKNOWN   0 /* the response did not parse: judge by the code */
#define GOWITHME_REPLY_RECORDED  1 /* recorded */
#define GOWITHME_REPLY_DUPLICATE 2 /* was already on the server */
#define GOWITHME_REPLY_NOT_GAME  3 /* rejected: not a game (store, utility) */
#define GOWITHME_REPLY_REFUSED   4 /* rejected for another reason */

/* Parses the response to a batch of one session. reply is the whole response, with
 * headers. *total receives the total for the game in seconds, or 0 if the server
 * did not give it or the response is ambiguous. */
static int gowithme_reply_outcome(const char *reply, size_t len, uint32_t *total)
{
	static const char accepted_key[] = "\"accepted\":";
	static const char rejected_key[] = "\"rejected\":[";
	static const char total_key[]    = "\"totalSeconds\":";
	static const char not_game[]     = "\"reason\":\"non-game title\"";

	const char *end = reply + len;
	const char *body = gowithme_reply_find(reply, end, "\r\n\r\n");
	uint64_t accepted = 0, seconds = 0;

	*total = 0;

	if(!body) return GOWITHME_REPLY_UNKNOWN;

	const char *p = gowithme_reply_find(body, end, accepted_key);
	if(!p || !gowithme_reply_number(p + sizeof(accepted_key) - 1, end, &accepted))
		return GOWITHME_REPLY_UNKNOWN;

	if(accepted == 0)
	{
		p = gowithme_reply_find(body, end, rejected_key);
		if(!p) return GOWITHME_REPLY_UNKNOWN;

		p += sizeof(rejected_key) - 1;
		if(p >= end) return GOWITHME_REPLY_UNKNOWN;
		if(*p == ']') return GOWITHME_REPLY_DUPLICATE;

		return gowithme_reply_find(p, end, not_game) ? GOWITHME_REPLY_NOT_GAME
		                                             : GOWITHME_REPLY_REFUSED;
	}

	if(accepted != 1) return GOWITHME_REPLY_UNKNOWN;

	p = gowithme_reply_find(body, end, total_key);
	if(!p) return GOWITHME_REPLY_RECORDED;

	const char *value = p + sizeof(total_key) - 1;

	/* A second totalSeconds: there is more than one line in the response, so it is unclear whose total it is. */
	if(gowithme_reply_find(value, end, total_key)) return GOWITHME_REPLY_RECORDED;

	if(gowithme_reply_number(value, end, &seconds))
		*total = seconds > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)seconds;

	return GOWITHME_REPLY_RECORDED;
}

/* Response to POST /ingest/v1/trophies: {"new":2,"known":17,"firstSeed":false}.
 * Returns how many trophies the server saw for the first time, 0 if the reply
 * did not parse. That alone is not "just earned": a newly linked console's whole
 * history is new to the server, so the caller bounds it by when the trophies
 * were earned (trophy_upload.h). */
static uint32_t gowithme_reply_trophies_new(const char *reply, size_t len)
{
	static const char new_key[] = "\"new\":";
	const char *end = reply + len;
	const char *body = gowithme_reply_find(reply, end, "\r\n\r\n");
	uint64_t n = 0;

	if(!body) return 0;

	const char *p = gowithme_reply_find(body, end, new_key);
	if(!p || !gowithme_reply_number(p + sizeof(new_key) - 1, end, &n)) return 0;

	return n > 0xFFFFu ? 0xFFFFu : (uint32_t)n;
}

/* How many trophies of the set the server took: new and known together. It
 * skips a trophy whose time it does not believe (later than its own clock) and
 * still answers 200, so fewer than were sent means that some did not arrive.
 * -1 if the reply did not parse: by the contract the code is then enough. */
static int gowithme_reply_trophies_taken(const char *reply, size_t len)
{
	static const char new_key[] = "\"new\":", known_key[] = "\"known\":";
	const char *end = reply + len;
	const char *body = gowithme_reply_find(reply, end, "\r\n\r\n");
	uint64_t unseen = 0, known = 0;

	if(!body) return -1;

	const char *p = gowithme_reply_find(body, end, new_key);
	if(!p || !gowithme_reply_number(p + sizeof(new_key) - 1, end, &unseen)) return -1;

	p = gowithme_reply_find(body, end, known_key);
	if(!p || !gowithme_reply_number(p + sizeof(known_key) - 1, end, &known)) return -1;

	if(unseen > 0xFFFFu || known > 0xFFFFu) return -1;
	return (int)(unseen + known);
}

/* Response to POST /ingest/v1/heartbeat, whose body starts
 * {"sessionsWatermark":"…","resyncTrophies":false,…}: whether the server asks
 * for every trophy set again. 1 yes, 0 no, -1 while what has been read does not
 * hold the answer yet. */
static int gowithme_reply_resync(const char *reply, size_t len)
{
	static const char key[] = "\"resyncTrophies\":";
	const char *end = reply + len;
	const char *body = gowithme_reply_find(reply, end, "\r\n\r\n");

	if(!body) return -1;

	const char *p = gowithme_reply_find(body, end, key);
	if(!p) return -1;

	p += sizeof(key) - 1;
	while(p < end && *p == ' ') p++;

	if(p + 4 <= end && gowithme_strncmp(p, "true", 4) == 0) return 1;
	if(p + 5 <= end && gowithme_strncmp(p, "false", 5) == 0) return 0;

	return -1;
}

#endif /* GOWITHME_REPLY_H */
