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
#define REPLY_SIZE 8192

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

/* A connected socket to the server, or ERROR_*. */
static int server_socket(const settings_t *server)
{
	struct sockaddr_in address;
	struct timeval timeout = { TIMEOUT_SEC, 0 };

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

	int s = socket(AF_INET, SOCK_STREAM, 0);
	if(s < 0) return ERROR_SOCKET;
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

	if(connect(s, (struct sockaddr *)&address, sizeof(address)) < 0) { socketclose(s); return ERROR_CONNECT; }
	return s;
}

/* The request head and body in one buffer; its length, or 0 when it does not fit.
  * json is NULL for a GET; token is the console's key, NULL before it has one. */
static int request_text(char *out, size_t size, const settings_t *server, const char *path,
                        const char *token, const char *json)
{
	char host_line[128], auth[192] = "";

	if(server->port == 80) snprintf(host_line, sizeof(host_line), "%s", server->host);
	else                   snprintf(host_line, sizeof(host_line), "%s:%u", server->host, server->port);
	if(token && token[0]) snprintf(auth, sizeof(auth), "Authorization: Bearer %s\r\n", token);

	int length;
	if(json)
		length = snprintf(out, size,
			"POST %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: " USER_AGENT "\r\n"
			"X-Client-Version: " GOWITHME_VERSION "\r\n%sContent-Type: application/json\r\n"
			"Content-Length: %u\r\nConnection: close\r\n\r\n%s",
			path, host_line, auth, (unsigned)strlen(json), json);
	else
		length = snprintf(out, size,
			"GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: " USER_AGENT "\r\n"
			"X-Client-Version: " GOWITHME_VERSION "\r\n%sConnection: close\r\n\r\n",
			path, host_line, auth);
	return length > 0 && (size_t)length < size ? length : 0;
}

/* POST with a JSON body, or GET without one. HTTP status or ERROR_*; the reply
  * body goes to *body. */
static int request(const settings_t *server, const char *path, const char *token, const char *json,
                   char *reply, size_t size, const char **body)
{
	char text[1536];

	*body = "";
	reply[0] = 0;

	int length = request_text(text, sizeof(text), server, path, token, json);
	if(!length) return ERROR_SEND;

	int s = server_socket(server);
	if(s < 0) return s;
	if(send(s, text, (size_t)length, 0) != length) { socketclose(s); return ERROR_SEND; }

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

/* One JSON string starting at its opening quote, escapes resolved; where it
  * ends, or NULL when it is cut short. What does not fit in out is dropped. */
static const char *json_text(const char *p, char *out, size_t size)
{
	size_t n = 0;

	out[0] = 0;
	if(*p != '"') return NULL;

	for(p++; *p && *p != '"'; p++)
	{
		unsigned code = (unsigned char)*p;
		if(*p == '\\' && p[1])
		{
			p++;
			if(*p == 'n' || *p == 't' || *p == 'r') code = ' ';
			else if(*p == 'u')
			{
				char hex[5] = "";
				for(int i = 0; i < 4 && p[1]; i++) hex[i] = *++p;
				code = (unsigned)strtoul(hex, NULL, 16);
			}
			else code = (unsigned char)*p;

			if(code >= 0x80)
			{
				/* \uXXXX of the basic plane, as UTF-8. */
				char utf[4];
				int len = 0;
				if(code < 0x800) { utf[len++] = (char)(0xC0 | code >> 6); }
				else { utf[len++] = (char)(0xE0 | code >> 12); utf[len++] = (char)(0x80 | (code >> 6 & 0x3F)); }
				utf[len++] = (char)(0x80 | (code & 0x3F));
				if(n + (size_t)len < size) { memcpy(out + n, utf, (size_t)len); n += (size_t)len; }
				continue;
			}
		}
		if(n + 1 < size) out[n++] = (char)code;
	}
	out[n] = 0;
	return *p == '"' ? p + 1 : NULL;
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

	int status = request(server, "/ingest/v1/pair", NULL, json, reply, sizeof(reply), &body);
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

	int status = request(server, "/ingest/v1/pair/poll", NULL, json, reply, sizeof(reply), &body);
	if(status == 404 || status == 410) return POLL_EXPIRED;
	if(status != 200) return POLL_UNREACHABLE;

	json_string(body, "status", status_text, sizeof(status_text));
	if(strcmp(status_text, "paired") != 0) return POLL_PENDING;

	json_string(body, "profileUrl", profile_url, size);
	return POLL_PAIRED;
}

int console_heartbeat(const settings_t *server, const char *account, const char *console_id,
                      const char *firmware, const char *cfw, console_reply_t *out)
{
	char json[512], reply[REPLY_SIZE];
	char *p = json;
	const char *end = json + sizeof(json);
	const char *body;

	memset(out, 0, sizeof(*out));

	/* As the plugin's own heartbeat with nobody playing (plugin/record.h): the
	  * server keeps the system a heartbeat names and forgets it when one names none. */
	p = gowithme_lit(p, end, "{\"current\":[]");
	if(firmware[0] || cfw[0])
	{
		p = gowithme_lit(p, end, ",\"system\":{");
		if(firmware[0]) p = gowithme_json_kv(p, end, "firmware", firmware);
		if(firmware[0] && cfw[0]) p = gowithme_lit(p, end, ",");
		if(cfw[0]) p = gowithme_json_kv(p, end, "cfw", cfw);
		p = gowithme_lit(p, end, "}");
	}
	if(console_id[0]) { p = gowithme_lit(p, end, ","); p = gowithme_json_kv(p, end, "consoleId", console_id); }
	if(account[0])
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "foregroundAccount", account);
		p = gowithme_lit(p, end, ",\"profileCodeWanted\":true");
	}
	gowithme_lit(p, end, "}");

	int status = request(server, "/ingest/v1/heartbeat", server->token, json, reply, sizeof(reply), &body);
	if(status != 200) return status;

	json_string(body, "profileUrl", out->profile_url, sizeof(out->profile_url));
	json_string(body, "profileCode", out->code, sizeof(out->code));
	json_string(body, "latestVersion", out->latest, sizeof(out->latest));

	const char *unclaimed = json_value(body, "profileUnclaimed");
	out->unclaimed = unclaimed && *unclaimed == 't';

	const char *recorded = json_value(body, "recorded");
	if(recorded && *recorded == '{')
	{
		out->recorded = 1;
		out->seconds = (unsigned)json_int(recorded, "seconds", 0);
		out->games = json_int(recorded, "games", 0);
		out->trophies = json_int(recorded, "trophies", 0);
	}
	return 200;
}

int update_check(const settings_t *server, const char *from, update_t *out)
{
	char path[96], reply[REPLY_SIZE];
	const char *body;

	memset(out, 0, sizeof(*out));
	snprintf(path, sizeof(path), "/ingest/v1/client-update?from=%s", from);

	int status = request(server, path, server->token, NULL, reply, sizeof(reply), &body);
	if(status != 200) return status;

	json_string(body, "version", out->version, sizeof(out->version));

	const char *file = json_value(body, "file");
	if(!file || *file != '{') return ERROR_ANSWER;
	json_string(file, "sha256", out->sha256, sizeof(out->sha256));
	const char *size = json_value(file, "size");
	out->size = size ? (unsigned)strtoul(size, NULL, 10) : 0;

	const char *notes = json_value(body, "notes");
	if(notes && *notes == '[')
	{
		for(notes++; out->note_count < UPDATE_NOTES; )
		{
			while(*notes == ' ' || *notes == ',' || *notes == '\n') notes++;
			if(*notes != '"') break;
			notes = json_text(notes, out->notes[out->note_count], sizeof(out->notes[0]));
			if(!notes) break;
			if(out->notes[out->note_count][0]) out->note_count++;
		}
	}

	return out->version[0] && out->size && strlen(out->sha256) == 64 ? 200 : ERROR_ANSWER;
}

int update_fetch(const settings_t *server, const update_t *update, unsigned char **data)
{
	char path[96], text[1024], head[2048];

	*data = NULL;
	if(update->size == 0 || update->size > UPDATE_SIZE_MAX) return ERROR_ANSWER;

	snprintf(path, sizeof(path), "/ingest/v1/client-update/file?version=%s", update->version);
	int length = request_text(text, sizeof(text), server, path, server->token, NULL);
	if(!length) return ERROR_SEND;

	int s = server_socket(server);
	if(s < 0) return s;
	if(send(s, text, (size_t)length, 0) != length) { socketclose(s); return ERROR_SEND; }

	/* The head first, then exactly the bytes the server promised. */
	size_t have = 0;
	char *head_end = NULL;
	while(!head_end && have < sizeof(head) - 1)
	{
		int got = recv(s, head + have, sizeof(head) - 1 - have, 0);
		if(got <= 0) break;
		have += (size_t)got;
		head[have] = 0;
		head_end = strstr(head, "\r\n\r\n");
	}
	if(!head_end || strncmp(head, "HTTP/1.", 7) != 0) { socketclose(s); return have ? ERROR_ANSWER : ERROR_RECEIVE; }

	int status = atoi(head + 9);
	const char *declared = find_ci(head, head_end, "content-length:");
	if(status != 200 || !declared || strtoul(declared + 15, NULL, 10) != update->size)
	{
		socketclose(s);
		return status != 200 ? status : ERROR_ANSWER;
	}

	unsigned char *file = malloc(update->size);
	if(!file) { socketclose(s); return ERROR_ANSWER; }

	size_t total = have - (size_t)(head_end + 4 - head);
	if(total > update->size) total = update->size;
	memcpy(file, head_end + 4, total);
	while(total < update->size)
	{
		int got = recv(s, file + total, update->size - total, 0);
		if(got <= 0) break;
		total += (size_t)got;
	}
	socketclose(s);

	if(total != update->size) { free(file); return ERROR_RECEIVE; }
	*data = file;
	return 200;
}
