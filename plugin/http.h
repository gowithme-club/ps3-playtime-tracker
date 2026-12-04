/* Minimal HTTP client.
 *
 * Exactly what docs/ingest-api-v1-client.md requires: POST with a JSON body,
 * an Authorization header and a mandatory Content-Length. HTTP/1.1,
 * `Connection: close`, no keep-alive and no chunked. TLS is not needed: the server
 * accepts plain HTTP, and the PS3 has no TLS stack anyway.
 *
 * Plus X-Client-Version on every request. The header is optional, the server
 * takes it from the heartbeat and shows it in the device row on /health.
 * The plugin ends up on consoles we cannot reach, and when a
 * bug report comes in, this is the only way to tell which build it is. The value is
 * the bare version: the server already knows the platform from the device token and writes
 * it in the same row, so a client name there would repeat it. The client name
 * lives in User-Agent, where it cannot be taken from anywhere else: for HTTP logs.
 *
 * Request building and status-line parsing are separate from sockets and are covered by a
 * host test; the network part itself is not built under GOWITHME_HOST_TEST.
 */

#ifndef GOWITHME_HTTP_H
#define GOWITHME_HTTP_H

#include <stdint.h>
#include <stddef.h>

#include "json.h"
#include "version.h"

/* The X-Client-Version value is the version itself from version.h, that is, from the same
 * place as in the CHANGELOG. The server cuts the string to 32 characters and keeps
 * only printable ASCII, so it is short and has no Cyrillic. */
#define GOWITHME_CLIENT_ID GOWITHME_VERSION

/* User-Agent: the client name in the same form as the Switch module's
 * (switch-plugin/<version>). */
#define GOWITHME_USER_AGENT "ps3-plugin/" GOWITHME_VERSION

/* Headers with some margin: the host and token are bounded by the config. */
#define GOWITHME_HTTP_HEAD_MAX 512

/* How long we wait for the network. The console may be behind slow Wi-Fi, but the
 * thread must not hang for long either: it also polls the game. */
#define GOWITHME_HTTP_TIMEOUT_SEC 15

/* How long we wait for the rest of a response once its beginning has arrived. After
 * the response the server closes the connection itself (we ask for Connection: close); if it did not
 * close and is silent, there is nothing more to wait for. */
#define GOWITHME_HTTP_TAIL_TIMEOUT_SEC 2

/* How much is read for a request that needs only the code and Date from the response. */
#define GOWITHME_HTTP_HEAD_READ 256

/* Negative codes are ours, not the server's. */
#define GOWITHME_HTTP_ERR_SOCKET  (-1)
#define GOWITHME_HTTP_ERR_RESOLVE (-2)
#define GOWITHME_HTTP_ERR_CONNECT (-3)
#define GOWITHME_HTTP_ERR_SEND    (-4)
#define GOWITHME_HTTP_ERR_RECV    (-5)
#define GOWITHME_HTTP_ERR_PARSE   (-6)

static size_t gowithme_build_request(char *out, size_t out_size,
                                const char *path, const char *host,
                                uint16_t port, const char *token,
                                size_t body_len)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "POST ");
	p = gowithme_lit(p, end, path);
	p = gowithme_lit(p, end, " HTTP/1.1\r\nHost: ");
	p = gowithme_lit(p, end, host);

	/* A non-standard port must be given in Host. */
	if(port != 80)
	{
		p = gowithme_lit(p, end, ":");
		p = gowithme_u64(p, end, port);
	}

	p = gowithme_lit(p, end, "\r\nAuthorization: Bearer ");
	p = gowithme_lit(p, end, token);
	p = gowithme_lit(p, end, "\r\nUser-Agent: " GOWITHME_USER_AGENT);
	p = gowithme_lit(p, end, "\r\nX-Client-Version: " GOWITHME_CLIENT_ID);
	p = gowithme_lit(p, end, "\r\nContent-Type: application/json\r\nContent-Length: ");
	p = gowithme_u64(p, end, body_len);
	p = gowithme_lit(p, end, "\r\nConnection: close\r\n\r\n");

	return (size_t)(p - out);
}

/* From "HTTP/1.1 200 OK" we extract 200. Under 12 bytes, the response is not ours. */
static int gowithme_parse_status(const char *resp, size_t len)
{
	if(len < 12) return GOWITHME_HTTP_ERR_PARSE;
	if(resp[0] != 'H' || resp[1] != 'T' || resp[2] != 'T' || resp[3] != 'P')
		return GOWITHME_HTTP_ERR_PARSE;

	const char *p = resp;
	const char *stop = resp + len;

	while(p < stop && *p != ' ') p++;
	while(p < stop && *p == ' ') p++;

	int code = 0, digits = 0;
	while(p < stop && *p >= '0' && *p <= '9' && digits < 3)
	{
		code = code * 10 + (*p++ - '0');
		digits++;
	}

	return (digits == 3) ? code : GOWITHME_HTTP_ERR_PARSE;
}

/* The response has ended: the last chunk of a chunked body is "0" and an empty line. */
static int gowithme_http_reply_done(const char *reply, size_t len)
{
	static const char tail[] = "\r\n0\r\n\r\n";
	const size_t n = sizeof(tail) - 1;

	return len >= n && gowithme_strncmp(reply + len - n, tail, n) == 0;
}

#ifndef GOWITHME_HOST_TEST

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/time.h>

#include "config.h"
#include "clock.h"

/* Sends the body and returns the HTTP code of the response or GOWITHME_HTTP_ERR_*.
 *
 * The response goes into resp (with a terminator), its length into *resp_len. whole == 0:
 * only the beginning is read, with one recv: the code and the Date header; this is how
 * heartbeat and trophies go. whole != 0: the response is read to the end until the server closes
 * the connection, or the body or the buffer ends: sending sessions needs the body
 * (reply.h). */
static int gowithme_http_exchange(const gowithme_config_t *cfg, const char *path,
                             const char *body, size_t body_len,
                             char *resp, size_t resp_size, size_t *resp_len, int whole)
{
	struct sockaddr_in sin;
	struct timeval tv;
	char head[GOWITHME_HTTP_HEAD_MAX];

	*resp_len = 0;
	resp[0] = 0;

	int s = socket(AF_INET, SOCK_STREAM, 0);
	if(s < 0) return GOWITHME_HTTP_ERR_SOCKET;

	for(size_t i = 0; i < sizeof(sin); i++) ((char *)&sin)[i] = 0;
	sin.sin_family = AF_INET;
	sin.sin_port = htons(cfg->port);

	unsigned int ip = inet_addr(cfg->host);
	if(ip != (unsigned int)-1)
	{
		sin.sin_addr.s_addr = ip;
	}
	else
	{
		struct hostent *hp = gethostbyname(cfg->host);
		if(!hp) { socketclose(s); return GOWITHME_HTTP_ERR_RESOLVE; }

		sin.sin_family = hp->h_addrtype;
		for(int i = 0; i < hp->h_length && i < 4; i++)
			((char *)&sin.sin_addr)[i] = hp->h_addr[i];
	}

	tv.tv_sec = GOWITHME_HTTP_TIMEOUT_SEC;
	tv.tv_usec = 0;
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

	if(connect(s, (struct sockaddr *)&sin, sizeof(sin)) < 0)
	{
		socketclose(s);
		return GOWITHME_HTTP_ERR_CONNECT;
	}

	size_t head_len = gowithme_build_request(head, sizeof(head), path, cfg->host,
	                                    cfg->port, cfg->token, body_len);

	if(send(s, head, head_len, 0) < 0 ||
	   (body_len && send(s, body, body_len, 0) < 0))
	{
		socketclose(s);
		return GOWITHME_HTTP_ERR_SEND;
	}

	int got = recv(s, resp, resp_size - 1, 0);

	if(got <= 0)
	{
		socketclose(s);
		return GOWITHME_HTTP_ERR_RECV;
	}

	size_t total = (size_t)got;

	/* Headers are parsed up to the terminator, not only by length. */
	resp[total] = 0;

	/* The Date header is in every response: we correct the console clock by it.
	 * Immediately, on the first chunk: reading the tail below may take seconds,
	 * and the correction compares Date with the clock at the moment the response arrives. */
	gowithme_clock_sync(resp, total);

	int code = gowithme_parse_status(resp, total);

	if(whole)
	{
		tv.tv_sec = GOWITHME_HTTP_TAIL_TIMEOUT_SEC;
		setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

		while(total < resp_size - 1 && !gowithme_http_reply_done(resp, total))
		{
			got = recv(s, resp + total, resp_size - 1 - total, 0);
			if(got <= 0) break;

			total += (size_t)got;
		}

		resp[total] = 0;
	}

	socketclose(s);

	*resp_len = total;

	return code;
}

/* A request that needs only the code from the response: by the contract it is enough,
 * see docs/DEVELOPMENT.md. */
static int gowithme_http_post(const gowithme_config_t *cfg, const char *path,
                         const char *body, size_t body_len)
{
	char resp[GOWITHME_HTTP_HEAD_READ];
	size_t resp_len;

	return gowithme_http_exchange(cfg, path, body, body_len, resp, sizeof(resp), &resp_len, 0);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_HTTP_H */
