/* Host test of the HTTP client: building a request and parsing the status line.
 *
 * Checked against the raw example in docs/ingest-api-v1-client.md.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "http.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:\n%s\n    expected:\n%s\n", what, got, want);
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
	char buf[GOWITHME_HTTP_HEAD_MAX];

	printf("building a request:\n");

	gowithme_build_request(buf, sizeof(buf), "/ingest/v1/heartbeat", "gowithme.club",
	                  80, "dev_7f3a_secret", 187);
	check("example from the document", buf,
	      "POST /ingest/v1/heartbeat HTTP/1.1\r\n"
	      "Host: gowithme.club\r\n"
	      "Authorization: Bearer dev_7f3a_secret\r\n"
	      "User-Agent: ps3-plugin/" GOWITHME_VERSION "\r\n"
	      "X-Client-Version: " GOWITHME_VERSION "\r\n"
	      "Content-Type: application/json\r\n"
	      "Content-Length: 187\r\n"
	      "Connection: close\r\n\r\n");

	gowithme_build_request(buf, sizeof(buf), "/ingest/v1/sessions", "192.168.1.10",
	                  8080, "tok", 42);
	check("a non-standard port goes into Host", buf,
	      "POST /ingest/v1/sessions HTTP/1.1\r\n"
	      "Host: 192.168.1.10:8080\r\n"
	      "Authorization: Bearer tok\r\n"
	      "User-Agent: ps3-plugin/" GOWITHME_VERSION "\r\n"
	      "X-Client-Version: " GOWITHME_VERSION "\r\n"
	      "Content-Type: application/json\r\n"
	      "Content-Length: 42\r\n"
	      "Connection: close\r\n\r\n");

	/* A server requirement: the value is at most 32 characters and printable ASCII only,
	 * otherwise it gets cut and garbage lands in the UI. We check the string itself,
	 * not how we put it in. */
	{
		const char *id = GOWITHME_CLIENT_ID;
		size_t n = strlen(id);
		int printable = 1;

		for(size_t i = 0; i < n; i++)
			if(id[i] < 0x20 || id[i] > 0x7E) printable = 0;

		check_int("the X-Client-Version value is no longer than 32 characters", n <= 32, 1);
		check_int("and consists of printable ASCII only", printable, 1);
	}

	printf("parsing a reply:\n");

	check_int("200", gowithme_parse_status("HTTP/1.1 200 OK\r\n\r\n", 19), 200);
	check_int("401", gowithme_parse_status("HTTP/1.1 401 Unauthorized\r\n", 27), 401);
	check_int("429", gowithme_parse_status("HTTP/1.1 429 Too Many Requests\r\n", 32), 429);
	check_int("500", gowithme_parse_status("HTTP/1.0 500 Internal Server Error\r\n", 36), 500);

	check_int("garbage instead of a reply", gowithme_parse_status("nonsense", 8), GOWITHME_HTTP_ERR_PARSE);
	check_int("truncated reply", gowithme_parse_status("HTTP/1.1", 8), GOWITHME_HTTP_ERR_PARSE);
	check_int("empty reply", gowithme_parse_status("", 0), GOWITHME_HTTP_ERR_PARSE);
	check_int("code not of three digits", gowithme_parse_status("HTTP/1.1 20 OK\r\n", 16), GOWITHME_HTTP_ERR_PARSE);

	/* Headers must not run past the buffer with a long token. */
	{
		enum { LIMIT = 80, GUARD = 8 };
		char small[LIMIT + GUARD];
		char token[256];

		memset(small, 0x7F, sizeof(small));
		memset(token, 'x', sizeof(token) - 1);
		token[sizeof(token) - 1] = 0;

		size_t n = gowithme_build_request(small, LIMIT, "/ingest/v1/sessions",
		                             "gowithme.club", 80, token, 100);

		int guard_ok = 1;
		for(int i = LIMIT; i < LIMIT + GUARD; i++) if(small[i] != 0x7F) guard_ok = 0;

		if(n < LIMIT && guard_ok && small[n] == 0)
			printf("  ok   does not write past the buffer\n");
		else { printf("  FAIL ran past the buffer: n=%zu\n", n); failures++; }
	}

	printf("end of the reply:\n");

	{
		/* A reply through Cloudflare comes in chunks; the last one is "0" and an empty
		 * line. Reading ends on it, without waiting for the connection
		 * to close. */
		static const char whole[] = "HTTP/1.1 200 OK\r\n\r\n2b\r\n{\"accepted\":1}\r\n0\r\n\r\n";
		static const char part[]  = "HTTP/1.1 200 OK\r\n\r\n2b\r\n{\"accepted\":1}\r\n";
		static const char zero[]  = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n";

		if(gowithme_http_reply_done(whole, sizeof(whole) - 1) &&
		   !gowithme_http_reply_done(part, sizeof(part) - 1) &&
		   !gowithme_http_reply_done(zero, sizeof(zero) - 1) &&
		   !gowithme_http_reply_done("0\r\n", 3))
			printf("  ok   the last body chunk is recognised, the middle one is not\n");
		else { printf("  FAIL the end of the reply was determined wrongly\n"); failures++; }
	}

	printf("whose reply it is:\n");

	{
		static const char server[] = "HTTP/1.1 401 Unauthorized\r\nDate: Fri, 02 Oct 2026 12:00:00 GMT\r\n"
		                             "Content-Type: application/json; charset=utf-8\r\n\r\n{\"error\":\"no\"}";
		static const char router[] = "HTTP/1.1 200 OK\r\nDate: Thu, 01 Jan 2015 00:12:00 GMT\r\n"
		                             "Content-Type: text/html\r\n\r\n<html>application/json</html>";
		static const char bare[]   = "HTTP/1.1 200 OK\r\n\r\n";
		static const char cut[]    = "HTTP/1.1 200 OK\r\nContent-Type: application/js";

		check_int("JSON: the server's own, an error too", gowithme_http_ours(server, sizeof(server) - 1), 1);
		check_int("a page: a router's or a provider's", gowithme_http_ours(router, sizeof(router) - 1), 0);
		check_int("no type at all", gowithme_http_ours(bare, sizeof(bare) - 1), 0);
		check_int("the headers cut before the type ends", gowithme_http_ours(cut, sizeof(cut) - 1), 0);
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
