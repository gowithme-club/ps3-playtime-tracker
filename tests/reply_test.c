/* Host test of parsing the server reply to sending sessions.
 *
 * The headers are as gowithme.club serves them through Cloudflare: more than a kilobyte
 * before the body, the body in chunks.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "reply.h"

static int failures = 0;

static void check(const char *what, uint32_t got, uint32_t want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: got %u, expected %u\n", what, got, want);
	failures++;
}

#define HEAD \
	"HTTP/1.1 200 OK\r\n" \
	"Date: Fri, 04 Dec 2026 08:48:13 GMT\r\n" \
	"Content-Type: application/json; charset=utf-8\r\n" \
	"Transfer-Encoding: chunked\r\n" \
	"Connection: close\r\n" \
	"Cache-Control: no-store\r\n" \
	"content-security-policy: default-src 'self'; script-src 'self' https://static.cloudflareinsights.com; " \
	"style-src 'self' 'unsafe-inline'; img-src 'self' data: https:; media-src 'self'; font-src 'self' data:; " \
	"connect-src 'self' https://cloudflareinsights.com; frame-ancestors 'none'; base-uri 'self'; form-action 'self'\r\n" \
	"permissions-policy: geolocation=(), camera=(), microphone=(), browsing-topics=()\r\n" \
	"referrer-policy: strict-origin-when-cross-origin\r\n" \
	"strict-transport-security: max-age=31536000; includeSubDomains\r\n" \
	"x-content-type-options: nosniff\r\n" \
	"x-frame-options: DENY\r\n" \
	"cf-cache-status: DYNAMIC\r\n" \
	"Report-To: {\"group\":\"cf-nel\",\"max_age\":604800,\"endpoints\":[{\"url\":\"https://a.nel.cloudflare.com/report/v4?s=abc\"}]}\r\n" \
	"Nel: {\"report_to\":\"cf-nel\",\"success_fraction\":0.0,\"max_age\":604800}\r\n" \
	"Server: cloudflare\r\n" \
	"CF-RAY: 0000000000000000-WAW\r\n" \
	"alt-svc: h3=\":443\"; ma=86400\r\n" \
	"\r\n"

#define ROW(total) \
	"{\"titleId\":\"BLES01138\",\"titleName\":\"Demon's Souls\"," \
	"\"startedAt\":\"2026-12-04T08:00:00Z\",\"endedAt\":\"2026-12-04T08:47:00Z\"," \
	"\"seconds\":2820,\"totalSeconds\":" total "}"

static uint32_t total_of(const char *reply)
{
	uint32_t total = 0;

	gowithme_reply_outcome(reply, strlen(reply), &total);
	return total;
}

static uint32_t outcome_of(const char *reply)
{
	uint32_t total = 0;

	return (uint32_t)gowithme_reply_outcome(reply, strlen(reply), &total);
}

int main(void)
{
	printf("game total from the server reply:\n");

	check("one recorded session",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":\"2026-12-04T08:47:00Z\",\"sessions\":[" ROW("43200") "]}\r\n0\r\n\r\n"),
	      43200);

	check("the server did not compute a total: null",
	      total_of(HEAD "d3\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("null") "]}\r\n0\r\n\r\n"),
	      0);

	check("duplicate: nothing recorded",
	      total_of(HEAD "5a\r\n{\"accepted\":0,\"duplicates\":1,\"rejected\":[],"
	               "\"sessionsWatermark\":\"2026-12-04T08:47:00Z\",\"sessions\":[]}\r\n0\r\n\r\n"),
	      0);

	check("two recorded: whose total it is cannot be told",
	      total_of(HEAD "1a0\r\n{\"accepted\":2,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("43200") "," ROW("900") "]}\r\n0\r\n\r\n"),
	      0);

	/* accepted says "one", but there are two rows: we trust the rows. */
	check("more than one total in the reply",
	      total_of(HEAD "1a0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("43200") "," ROW("900") "]}\r\n0\r\n\r\n"),
	      0);

	/* Quotes in the title are escaped, and a field name inside it is not a field. */
	check("a field name inside the game title does not count",
	      total_of(HEAD "f0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"x \\\"totalSeconds\\\":5 y\","
	               "\"seconds\":60,\"totalSeconds\":7200}]}\r\n0\r\n\r\n"),
	      7200);

	/* A chunk boundary in the middle of a number: the digits are not followed by a comma or a bracket. */
	check("a number split by a chunk boundary is not taken",
	      total_of(HEAD "c0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,"
	               "\"totalSeconds\":43\r\n5\r\n200}]}\r\n0\r\n\r\n"),
	      0);

	check("reply cut off before the total",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,\"totalSec"),
	      0);

	check("number cut off by the end of the buffer",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,\"totalSeconds\":43"),
	      0);

	check("no headers: not a reply",
	      total_of("{\"accepted\":1,\"sessions\":[" ROW("43200") "]}"), 0);

	check("server error",
	      total_of("HTTP/1.1 401 Unauthorized\r\nConnection: close\r\n\r\n"
	               "2b\r\n{\"error\":\"Invalid or missing device token\"}\r\n0\r\n\r\n"),
	      0);

	check("space after the colon",
	      total_of(HEAD "{\"accepted\": 1,\"sessions\":[{\"seconds\":60,\"totalSeconds\": 3600}]}"),
	      3600);

	check("a number over 32 bits does not overflow",
	      total_of(HEAD "{\"accepted\":1,\"sessions\":[{\"seconds\":60,\"totalSeconds\":99999999999}]}"),
	      0xFFFFFFFFu);

	printf("fate of a single session:\n");

	check("recorded",
	      outcome_of(HEAD "{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("43200") "]}"),
	      GOWITHME_REPLY_RECORDED);

	check("recorded, total not computed",
	      outcome_of(HEAD "{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("null") "]}"),
	      GOWITHME_REPLY_RECORDED);

	check("duplicate: already on the server",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":1,\"rejected\":[],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_DUPLICATE);

	/* The server does not count the homebrew store as a game and answers 200 anyway. */
	check("rejected: not a game",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rejected\":[{\"index\":0,"
	                 "\"reason\":\"non-game title\"}],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_NOT_GAME);

	check("rejected for another reason",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rejected\":[{\"index\":0,"
	                 "\"reason\":\"timestamp in the future\"}],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_REFUSED);

	check("reply without a body: judge by the code",
	      outcome_of("HTTP/1.1 200 OK\r\nConnection: close\r\n"), GOWITHME_REPLY_UNKNOWN);

	check("reply cut off before the list of rejections: judge by the code",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rej"), GOWITHME_REPLY_UNKNOWN);

	check("more than one accepted: judge by the code",
	      outcome_of(HEAD "{\"accepted\":2,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("1") "," ROW("2") "]}"),
	      GOWITHME_REPLY_UNKNOWN);

	if(strlen(HEAD) < 1000) { printf("  FAIL headers shorter than real ones: %zu\n", strlen(HEAD)); failures++; }

	printf("new trophies from the server reply:\n");
	check("new ones counted", gowithme_reply_trophies_new(HEAD "{\"new\":2,\"known\":17,\"firstSeed\":false}",
	      strlen(HEAD "{\"new\":2,\"known\":17,\"firstSeed\":false}")), 2);
	check("the account's first sync: the server's count as it is, the caller bounds it",
	      gowithme_reply_trophies_new(HEAD "{\"new\":318,\"known\":0,\"firstSeed\":true}",
	      strlen(HEAD "{\"new\":318,\"known\":0,\"firstSeed\":true}")), 318);
	check("a cut reply gives nothing", gowithme_reply_trophies_new(HEAD "{\"new\":2", strlen(HEAD "{\"new\":2")), 0);

	printf("how many trophies of a set the server took:\n");
#define TAKEN(json) gowithme_reply_trophies_taken(HEAD json, strlen(HEAD json))
	check("new and known together", TAKEN("{\"new\":2,\"known\":17,\"firstSeed\":false}"), 19);
	check("all of them skipped", TAKEN("{\"new\":0,\"known\":0,\"firstSeed\":true}"), 0);
	check("a reply without the counts says nothing", TAKEN("{\"ok\":true}"), -1);
	check("nor does a cut one", TAKEN("{\"new\":2,\"known\":1"), -1);

	printf("the server asks for every trophy set again:\n");
#define BEAT(flag) HEAD "{\"sessionsWatermark\":\"2026-12-20T10:00:00.000Z\",\"resyncTrophies\":" flag ",\"current\":[]}"
	check("asked", gowithme_reply_resync(BEAT("true"), strlen(BEAT("true"))), 1);
	check("not asked", gowithme_reply_resync(BEAT("false"), strlen(BEAT("false"))), 0);
	check("headers only so far: not known yet", gowithme_reply_resync(HEAD, strlen(HEAD)), -1);
	check("cut inside the value: not known yet",
	      gowithme_reply_resync(BEAT("true"), strlen(HEAD "{\"sessionsWatermark\":\"2026-12-20T10:00:00.000Z\",\"resyncTrophies\":tr")), -1);
	check("a reply without the field", gowithme_reply_resync(HEAD "{\"error\":\"unauthorized\"}",
	      strlen(HEAD "{\"error\":\"unauthorized\"}")), -1);
	check("the word in a header is not the field",
	      gowithme_reply_resync("HTTP/1.1 200 OK\r\nX-Note: \"resyncTrophies\":true\r\n\r\n{\"resyncTrophies\":false}",
	      strlen("HTTP/1.1 200 OK\r\nX-Note: \"resyncTrophies\":true\r\n\r\n{\"resyncTrophies\":false}")), 0);

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
