#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cell/sysmodule.h>
#include <netex/net.h>
#include <netex/libnetctl.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include "json.h"
#include "version.h"

#include "net.h"

#define USER_AGENT "ps3-installer/" GOWITHME_VERSION

/* How long we wait for the server. While waiting the screen stands still, so not long: the poll
  * repeats on its own in a few seconds. */
#define TIMEOUT_SEC 8

/* A reply via Cloudflare is about 1.3 KB, mostly headers; anything longer than
  * the buffer would be cut off silently. */
#define REPLY_SIZE 4096

#define ERROR_SOCKET   (-1)
#define ERROR_RESOLVE  (-2)
#define ERROR_CONNECT  (-3)
#define ERROR_SEND     (-4)
#define ERROR_RECEIVE  (-5)
#define ERROR_ANSWER   (-6)

static int opened;

void net_open(void)
{
	cellSysmoduleLoadModule(CELL_SYSMODULE_NET);
	cellSysmoduleLoadModule(CELL_SYSMODULE_NETCTL);
	if(sys_net_initialize_network() < 0) return;
	cellNetCtlInit();
	opened = 1;
}

void net_close(void)
{
	if(!opened) return;
	cellNetCtlTerm();
	sys_net_finalize_network();
	opened = 0;
}

int net_connected(void)
{
	int state = 0;
	return opened && cellNetCtlGetState(&state) == 0 && state == CELL_NET_CTL_STATE_IPObtained;
}

/* Case-insensitive search: HTTP headers are written any way. */
static const char *find_ci(const char *hay, const char *end, const char *needle)
{
	size_t n = strlen(needle);
	for(const char *p = hay; p + n <= end; p++)
	{
		size_t i = 0;
		while(i < n)
		{
			char a = p[i], b = needle[i];
			if(a >= 'A' && a <= 'Z') a = (char)(a + 32);
			if(a != b) break;
			i++;
		}
		if(i == n) return p;
	}
	return NULL;
}

/* The reply body in parts (Transfer-Encoding: chunked) is joined in place. */
static void unchunk(char *body)
{
	char *in = body, *out = body;
	for(;;)
	{
		char *line_end;
		unsigned long size = strtoul(in, &line_end, 16);
		char *data = strstr(line_end, "\r\n");
		if(!data || size == 0) break;
		data += 2;
		if(strlen(data) < size) size = strlen(data);
		memmove(out, data, size);
		out += size;
		in = data + size;
		if(in[0] == '\r' && in[1] == '\n') in += 2;
	}
	*out = 0;
}

/* POST with a JSON body. HTTP status or ERROR_*; the reply body goes to *body. */
static int post(const settings_t *server, const char *path, const char *json,
                char *reply, size_t size, const char **body)
{
	char request[1024];
	struct sockaddr_in address;
	struct timeval timeout = { TIMEOUT_SEC, 0 };

	*body = "";
	reply[0] = 0;

	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons((uint16_t)server->port);
	address.sin_addr.s_addr = inet_addr(server->host);
	if(address.sin_addr.s_addr == (in_addr_t)-1)
	{
		struct hostent *host = gethostbyname(server->host);
		if(!host || host->h_length != 4) return ERROR_RESOLVE;
		memcpy(&address.sin_addr, host->h_addr, 4);
	}

	char host_line[128];
	if(server->port == 80) snprintf(host_line, sizeof(host_line), "%s", server->host);
	else                   snprintf(host_line, sizeof(host_line), "%s:%u", server->host, server->port);

	int length = snprintf(request, sizeof(request),
		"POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: " USER_AGENT "\r\n"
		"X-Client-Version: " GOWITHME_VERSION "\r\nContent-Type: application/json\r\n"
		"Content-Length: %u\r\nConnection: close\r\n\r\n%s",
		path, host_line, (unsigned)strlen(json), json);
	if(length <= 0 || (size_t)length >= sizeof(request)) return ERROR_SEND;

	int s = socket(AF_INET, SOCK_STREAM, 0);
	if(s < 0) return ERROR_SOCKET;
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

	if(connect(s, (struct sockaddr *)&address, sizeof(address)) < 0) { socketclose(s); return ERROR_CONNECT; }
	if(send(s, request, (size_t)length, 0) != length) { socketclose(s); return ERROR_SEND; }

	size_t total = 0;
	for(;;)
	{
		int got = recv(s, reply + total, size - 1 - total, 0);
		if(got <= 0) break;
		total += (size_t)got;
		if(total >= size - 1) break;
	}
	socketclose(s);
	reply[total] = 0;

	if(total < 12 || strncmp(reply, "HTTP/1.", 7) != 0) return total ? ERROR_ANSWER : ERROR_RECEIVE;
	int status = atoi(reply + 9);

	char *head_end = strstr(reply, "\r\n\r\n");
	if(!head_end) return ERROR_ANSWER;
	char *content = head_end + 4;
	if(find_ci(reply, head_end, "transfer-encoding: chunked")) unchunk(content);
	*body = content;
	return status;
}

/* The value of a top-level key; server replies are flat, this is enough. */
static const char *json_value(const char *json, const char *key)
{
	char pattern[48];
	snprintf(pattern, sizeof(pattern), "\"%s\"", key);

	for(const char *p = json; (p = strstr(p, pattern)); )
	{
		p += strlen(pattern);
		while(*p == ' ') p++;
		if(*p != ':') continue;
		p++;
		while(*p == ' ') p++;
		return p;
	}
	return NULL;
}

static int json_string(const char *json, const char *key, char *out, size_t size)
{
	const char *p = json_value(json, key);
	size_t n = 0;

	out[0] = 0;
	if(!p || *p != '"') return 0;

	for(p++; *p && *p != '"' && n + 1 < size; p++)
	{
		if(*p == '\\' && p[1]) p++;
		out[n++] = *p;
	}
	out[n] = 0;
	return *p == '"';
}

static int json_int(const char *json, const char *key, int fallback)
{
	const char *p = json_value(json, key);
	return p && *p >= '0' && *p <= '9' ? atoi(p) : fallback;
}

int pair_start(const settings_t *server, const char *device, const char *console_id,
               const char *firmware, const char *cfw, pairing_t *out)
{
	char json[512], reply[REPLY_SIZE];
	char *p = json;
	const char *end = json + sizeof(json);
	const char *body;

	memset(out, 0, sizeof(*out));

	p = gowithme_lit(p, end, "{\"platform\":\"ps3\"");
	if(device[0])     { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "device", device); }
	if(console_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "consoleId", console_id); }
	if(firmware[0] || cfw[0])
	{
		p = gowithme_lit(p, end, ",\"system\":{");
		if(firmware[0]) p = gowithme_json_kv(p, end, "firmware", firmware);
		if(firmware[0] && cfw[0]) p = gowithme_lit(p, end, ",");
		if(cfw[0]) p = gowithme_json_kv(p, end, "cfw", cfw);
		p = gowithme_lit(p, end, "}");
	}
	gowithme_lit(p, end, "}");

	int status = post(server, "/ingest/v1/pair", json, reply, sizeof(reply), &body);
	if(status != 200) return status;

	json_string(body, "code", out->code, sizeof(out->code));
	json_string(body, "secret", out->secret, sizeof(out->secret));
	out->interval = json_int(body, "interval", 5);
	if(out->interval < 2) out->interval = 2;

	return strlen(out->code) == 6 && out->secret[0] ? 200 : ERROR_ANSWER;
}

poll_t pair_poll(const settings_t *server, const char *secret, char *profile_url, size_t size)
{
	char json[192], reply[REPLY_SIZE], status_text[16];
	char *p = json;
	const char *end = json + sizeof(json);
	const char *body;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "secret", secret);
	gowithme_lit(p, end, "}");

	int status = post(server, "/ingest/v1/pair/poll", json, reply, sizeof(reply), &body);
	if(status == 404 || status == 410) return POLL_EXPIRED;
	if(status != 200) return POLL_UNREACHABLE;

	json_string(body, "status", status_text, sizeof(status_text));
	if(strcmp(status_text, "paired") != 0) return POLL_PENDING;

	json_string(body, "profileUrl", profile_url, size);
	return POLL_PAIRED;
}
