#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cell/cell_fs.h>
#include <cell/sysmodule.h>
#include <sysutil/sysutil_userinfo.h>

#include "config.h"
#include "autostart.h"
#include "migrate.h"

/* account.h asks vsh who is signed in, which a program cannot do: only its
  * reader of the local user name is used here, so both read a name alike. */
static void *getNIDfunc(const char *module, uint32_t nid) { (void)module; (void)nid; return NULL; }
#include "account.h"

#include "files.h"

#define APP_DIR          "/dev_hdd0/game/" TITLE_ID
#define OWN_DIR          APP_DIR "/USRDIR"
#define PLUGIN_SOURCE    OWN_DIR "/gowithme.club.sprx"
#define PROFILE_FILE     OWN_DIR "/profile.txt"
#define PLUGINS_DIR      "/dev_hdd0/plugins"
#define PLUGIN_TMP       PLUGINS_DIR "/gowithme.club.tmp"
#define CONFIG_TMP       PLUGINS_DIR "/gowithme.club.cfg.tmp"

#define CONFIG_MAX 2048

/* What the plugin says about itself (plugin/status.h). */
#define STATUS_FILE GOWITHME_QUEUE_DIR "/status.txt"
#define STATUS_MAX  4096

/* The whole file into a malloc buffer, with a zero at the end. NULL: no file or it is
  * larger than limit. */
static char *file_load(const char *path, size_t limit, size_t *size)
{
	CellFsStat st;
	int fd;
	uint64_t got = 0;

	*size = 0;
	if(cellFsStat(path, &st) != CELL_FS_SUCCEEDED || st.st_size > limit) return NULL;

	char *data = malloc((size_t)st.st_size + 1);
	if(!data) return NULL;

	if(cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) { free(data); return NULL; }
	int code = cellFsRead(fd, data, st.st_size, &got);
	cellFsClose(fd);

	if(code != CELL_FS_SUCCEEDED || got != st.st_size) { free(data); return NULL; }
	data[got] = 0;
	*size = (size_t)got;
	return data;
}

/* Writing through a temporary file: an interrupted write must not leave
  * half a file in place. */
static int file_replace(const char *path, const char *tmp, const char *data, size_t size)
{
	int fd;
	uint64_t put = 0;

	int code = cellFsOpen(tmp, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC, &fd, NULL, 0);
	if(code != CELL_FS_SUCCEEDED) return code;

	code = cellFsWrite(fd, data, size, &put);
	cellFsFsync(fd);
	cellFsClose(fd);

	if(code != CELL_FS_SUCCEEDED || put != size)
	{
		cellFsUnlink(tmp);
		return code != CELL_FS_SUCCEEDED ? code : -1;
	}

	cellFsUnlink(path);
	return cellFsRename(tmp, path);
}

void settings_read(settings_t *s)
{
	gowithme_config_t cfg;

	gowithme_config_load(&cfg);
	snprintf(s->token, sizeof(s->token), "%s", cfg.token);
	snprintf(s->host, sizeof(s->host), "%s", cfg.host);
	s->port = cfg.port;
	snprintf(s->account, sizeof(s->account), "%s", cfg.account);
	s->popups = cfg.popups;
}

int plugin_copy(int *changed)
{
	size_t size, have_size;

	*changed = 0;

	char *plugin = file_load(PLUGIN_SOURCE, 4 * 1024 * 1024, &size);
	if(!plugin) return -2;

	char *have = file_load(GOWITHME_PLUGIN_PATH, 4 * 1024 * 1024, &have_size);
	int same = have && have_size == size && memcmp(have, plugin, size) == 0;
	free(have);

	if(same) { free(plugin); return 0; }

	cellFsMkdir(PLUGINS_DIR, 0777);
	int code = file_replace(GOWITHME_PLUGIN_PATH, PLUGIN_TMP, plugin, size);
	free(plugin);

	if(code == 0) *changed = 1;
	return code;
}

/* The config line with the token key: this is how plugin/config.h reads it. */
/* Whether a config line sets key: "key = ...", spaces allowed around. */
static int is_key_line(const char *line, size_t len, const char *key)
{
	const size_t key_len = strlen(key);
	size_t i = 0;
	while(i < len && (line[i] == ' ' || line[i] == '\t')) i++;
	if(len - i < key_len || strncmp(line + i, key, key_len) != 0) return 0;
	for(i += key_len; i < len && (line[i] == ' ' || line[i] == '\t'); i++);
	return i < len && line[i] == '=';
}

/* Rewrites the config with line (empty: none) in place of every line that sets
  * key. The token goes first; any other key right after the token's line, or
  * first where there is none: the plugin reads only the start of the file. */
static int config_put(const char *key, const char *line)
{
	static char out[CONFIG_MAX + 256];
	size_t size, n = 0;
	const int first = strcmp(key, "token") == 0;
	int placed = !line[0];

	char *old = file_load(GOWITHME_CONFIG_FILE, CONFIG_MAX, &size);

	if(first && !placed) { n = (size_t)snprintf(out, sizeof(out), "%s", line); placed = 1; }

	for(size_t i = 0; old && i < size; )
	{
		size_t start = i;
		while(i < size && old[i] != '\n') i++;
		if(i < size) i++;

		size_t len = i - start;
		if(is_key_line(old + start, len, key)) continue;
		if(n + len >= sizeof(out)) break;
		memcpy(out + n, old + start, len);
		n += len;
		if(!placed && is_key_line(old + start, len, "token"))
		{
			if(out[n - 1] != '\n') n += (size_t)snprintf(out + n, sizeof(out) - n, "\r\n");
			n += (size_t)snprintf(out + n, sizeof(out) - n, "%s", line);
			placed = 1;
		}
	}
	free(old);

	if(!placed)
	{
		/* No token line: the line goes first. */
		const size_t length = strlen(line);
		if(n + length < sizeof(out))
		{
			memmove(out + length, out, n);
			memcpy(out, line, length);
			n += length;
		}
	}

	cellFsMkdir(PLUGINS_DIR, 0777);
	if(n == 0) { cellFsUnlink(GOWITHME_CONFIG_FILE); return 0; }
	return file_replace(GOWITHME_CONFIG_FILE, CONFIG_TMP, out, n);
}

int token_write(const char *token)
{
	char line[192] = "";
	if(token[0]) snprintf(line, sizeof(line), "token = %s\r\n", token);
	return config_put("token", line);
}

int popups_write(int on)
{
	return config_put("popups", on ? "popups = true\r\n" : "popups = false\r\n");
}

int autostart_add(void)
{
	return gowithme_autostart_ensure();
}

/* Whether only wait lines and blank lines are left: we created such a file
  * ourselves. */
static int only_waits(const char *text, size_t size)
{
	for(size_t i = 0; i < size; )
	{
		while(i < size && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) i++;
		if(i >= size) break;
		if(size - i < 4 || strncmp(text + i, "wait", 4) != 0) return 0;
		while(i < size && text[i] != '\n') i++;
	}
	return 1;
}

void autostart_drop(void)
{
	static char out[GOWITHME_AUTOEXEC_MAX];
	size_t size;

	char *old = file_load(GOWITHME_AUTOEXEC_FILE, GOWITHME_AUTOEXEC_MAX - 1, &size);
	if(!old || !strstr(old, GOWITHME_PLUGIN_PATH)) { free(old); return; }

	size_t n = gowithme_autostart_strip(out, old, size);
	free(old);

	if(only_waits(out, n)) cellFsUnlink(GOWITHME_AUTOEXEC_FILE);
	else file_replace(GOWITHME_AUTOEXEC_FILE, GOWITHME_AUTOEXEC_TMP, out, n);
}

void profile_read(char *out, size_t size)
{
	size_t got;
	char *text = file_load(PROFILE_FILE, 512, &got);

	out[0] = 0;
	if(!text) return;

	char *end = text;
	while(*end && *end != '\r' && *end != '\n') end++;
	*end = 0;
	snprintf(out, size, "%s", text);
	free(text);
}

void profile_write(const char *url)
{
	if(!url[0]) { cellFsUnlink(PROFILE_FILE); return; }
	file_replace(PROFILE_FILE, PROFILE_FILE ".tmp", url, strlen(url));
}

/* The plugin's directory (session queue, status, trophy cache) without subdirectories:
  * the plugin does not create them. */
static void data_dir_remove(void)
{
	int fd;
	CellFsDirent entry;
	uint64_t got;
	char path[CELL_FS_MAX_FS_PATH_LENGTH];

	if(cellFsOpendir(GOWITHME_QUEUE_DIR, &fd) != CELL_FS_SUCCEEDED) return;
	while(cellFsReaddir(fd, &entry, &got) == CELL_FS_SUCCEEDED && got > 0)
	{
		if(entry.d_type != CELL_FS_TYPE_REGULAR) continue;
		snprintf(path, sizeof(path), "%s/%s", GOWITHME_QUEUE_DIR, entry.d_name);
		cellFsUnlink(path);
	}
	cellFsClosedir(fd);
	cellFsRmdir(GOWITHME_QUEUE_DIR);
}

void plugin_files_remove(void)
{
	autostart_drop();
	cellFsUnlink(GOWITHME_PLUGIN_PATH);
	cellFsUnlink(GOWITHME_CONFIG_FILE);
	cellFsUnlink(PROFILE_FILE);
	data_dir_remove();
}

void legacy_adopt(void)
{
	gowithme_migrate_legacy();
	cellFsUnlink(GOWITHME_LEGACY_PLUGIN_PATH);
}

void foreground_account(const settings_t *s, char *out, size_t size, char *id, size_t id_size)
{
	CellUserInfoUserStat user;

	out[0] = 0;
	id[0] = 0;
	if(s->account[0]) { snprintf(out, size, "%s", s->account); return; }

	cellSysmoduleLoadModule(CELL_SYSMODULE_SYSUTIL_USERINFO);
	if(cellUserInfoGetStat(CELL_SYSUTIL_USERID_CURRENT, &user) != CELL_OK) return;

	/* The name comes from the file the plugin reads, cut the way it cuts it, so
	  * the server sees one profile and not two. */
	char dir[16], name[GOWITHME_ACCOUNT_MAX];
	snprintf(dir, sizeof(dir), "%08u", (unsigned)user.id);
	if(!gowithme_read_localusername(dir, name, sizeof(name))) return;
	snprintf(out, size, "%s", name);
	snprintf(id, id_size, "%s", dir);
}

/* A profile's folder is named with eight digits (plugin/account.h). */
static int profile_dir(const char *name)
{
	for(int i = 0; i < 8; i++) if(name[i] < '0' || name[i] > '9') return 0;
	return name[8] == 0;
}

int console_profiles(const settings_t *s, console_profile_t *out, int max)
{
	int fd, count = 0;
	CellFsDirent ent;
	uint64_t nread = 0;

	if(s->account[0]) return -1;
	if(cellFsOpendir(GOWITHME_HOME_DIR, &fd) != CELL_FS_SUCCEEDED) return -1;

	while(count < max && cellFsReaddir(fd, &ent, &nread) == CELL_FS_SUCCEEDED && nread)
	{
		if(!profile_dir(ent.d_name)) continue;
		if(!gowithme_read_localusername(ent.d_name, out[count].name, sizeof(out[count].name))) continue;
		snprintf(out[count].id, sizeof(out[count].id), "%s", ent.d_name);
		count++;
	}

	cellFsClosedir(fd);
	/* The installer runs under a profile, so none read means the read failed,
	  * and an empty list would tell the site the console has no profiles. */
	return count > 0 ? count : -1;
}

/* Seconds since 1970 of "2026-12-05T19:42:17Z"; 0 when it is not one. */
static int64_t iso_seconds(const char *t)
{
	int y, mo, d, h, mi, sec;
	if(sscanf(t, "%4d-%2d-%2dT%2d:%2d:%2d", &y, &mo, &d, &h, &mi, &sec) != 6) return 0;

	/* Days from the civil date. */
	y -= mo <= 2;
	const int era = y / 400, yoe = y - era * 400;
	const int doy = (153 * (mo + (mo > 2 ? -3 : 9)) + 2) / 5 + d - 1;
	const int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	const int64_t days = (int64_t)era * 146097 + doe - 719468;
	return days * 86400 + h * 3600 + mi * 60 + sec;
}

/* The value of "key = value" in status.txt, or NULL. */
static const char *status_value(const char *text, const char *key)
{
	size_t n = strlen(key);
	for(const char *line = text; line && *line; line = strchr(line, '\n'))
	{
		if(*line == '\n') line++;
		if(strncmp(line, key, n) == 0 && strncmp(line + n, " = ", 3) == 0) return line + n + 3;
	}
	return NULL;
}

int sent_minutes(void)
{
	size_t size;
	char *text = file_load(STATUS_FILE, STATUS_MAX, &size);
	if(!text) return -1;

	int minutes = -1;
	const char *updated = status_value(text, "updated"), *sent = status_value(text, "heartbeat");
	const char *code = sent ? strchr(sent, ' ') : NULL;
	if(updated && sent && code && atoi(code) == 200)
	{
		const int64_t now = iso_seconds(updated), then = iso_seconds(sent);
		if(now && then && now >= then) minutes = (int)((now - then) / 60);
	}
	free(text);
	return minutes;
}

#define UPDATE_MAGIC "gowithme.club update 1\n"
#define UPDATE_FILES 32

/* Only names of the program's own files: letters, digits, dot, dash, underscore,
  * one folder deep at most, nothing that climbs out. */
static int update_name_ok(const char *name, size_t len)
{
	int slashes = 0;
	if(len == 0 || len > 64 || name[0] == '/' || name[0] == '.') return 0;
	for(size_t i = 0; i < len; i++)
	{
		const char ch = name[i];
		if(ch == '/') { if(++slashes > 1 || name[i + 1] == '.') return 0; continue; }
		if(!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') ||
		     ch == '.' || ch == '-' || ch == '_')) return 0;
	}
	return name[len - 1] != '/';
}

int update_apply(const unsigned char *data, size_t size)
{
	struct { char name[72]; const unsigned char *bytes; size_t size; } files[UPDATE_FILES];
	int count = 0;
	const size_t magic = strlen(UPDATE_MAGIC);

	if(size < magic || memcmp(data, UPDATE_MAGIC, magic) != 0) return -10;

	/* The whole list is read before anything is written. */
	for(size_t at = magic; at < size; )
	{
		const unsigned char *line_end = memchr(data + at, '\n', size - at);
		if(!line_end || count == UPDATE_FILES) return -11;

		char *name;
		unsigned long length = strtoul((const char *)data + at, &name, 10);
		if(*name != ' ') return -11;
		name++;

		const size_t name_len = (size_t)((const char *)line_end - name);
		const size_t body = (size_t)(line_end + 1 - data);
		if(!update_name_ok(name, name_len) || length > size - body) return -12;

		memcpy(files[count].name, name, name_len);
		files[count].name[name_len] = 0;
		files[count].bytes = data + body;
		files[count].size = length;
		count++;
		at = body + length;
	}
	if(count == 0) return -11;

	char path[160], part[168];
	for(int i = 0; i < count; i++)
	{
		int fd;
		uint64_t put = 0;
		snprintf(part, sizeof(part), APP_DIR "/%s.part", files[i].name);

		int code = cellFsOpen(part, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC, &fd, NULL, 0);
		if(code == CELL_FS_SUCCEEDED)
		{
			code = cellFsWrite(fd, files[i].bytes, files[i].size, &put);
			cellFsFsync(fd);
			cellFsClose(fd);
			if(code == CELL_FS_SUCCEEDED && put != files[i].size) code = -13;
		}
		if(code != CELL_FS_SUCCEEDED)
		{
			for(int j = 0; j <= i; j++)
			{
				snprintf(part, sizeof(part), APP_DIR "/%s.part", files[j].name);
				cellFsUnlink(part);
			}
			return code;
		}
	}

	int result = 0;
	for(int i = 0; i < count; i++)
	{
		snprintf(path, sizeof(path), APP_DIR "/%s", files[i].name);
		snprintf(part, sizeof(part), APP_DIR "/%s.part", files[i].name);
		cellFsUnlink(path);
		int code = cellFsRename(part, path);
		if(code != CELL_FS_SUCCEEDED && result == 0) result = code;
	}
	return result;
}

/* ---------- the report from help ---------- */

/* What each file of the report may hold: together GOWITHME_REPORT_TEXT_MAX
  * (bodies.h) at most, the newest part of a file where it is longer. */
#define REPORT_STATUS_MAX   4096
#define REPORT_CONFIG_MAX   2048
#define REPORT_LOADER_MAX   2048
#define REPORT_OPEN_MAX     4096
#define REPORT_QUEUE_MAX    (16 * 1024)
#define REPORT_HOME_MAX     (8 * 1024)
#define BOOT_PLUGINS_FILE   "/dev_hdd0/boot_plugins.txt"
/* The plugin's open sessions (plugin/checkpoint.h). */
#define OPEN_FILE           GOWITHME_QUEUE_DIR "/open.jsonl"

/* The end of a file, at most keep bytes, from the start of a line; NULL with
  * no file. */
static char *file_tail(const char *path, size_t keep)
{
	size_t size;
	char *data = file_load(path, 2 * 1024 * 1024, &size);
	if(!data || size <= keep) return data;

	const char *from = data + size - keep;
	const char *line = memchr(from, '\n', keep);
	if(line) from = line + 1;
	memmove(data, from, (size_t)(data + size - from) + 1);
	return data;
}

/* The config as the plugin reads it, without the key's line. */
static char *config_without_token(void)
{
	size_t size, n = 0;
	char *data = file_load(GOWITHME_CONFIG_FILE, CONFIG_MAX, &size);
	if(!data) return NULL;

	for(size_t at = 0; at < size;)
	{
		const char *nl = memchr(data + at, '\n', size - at);
		const size_t len = nl ? (size_t)(nl - (data + at)) + 1 : size - at;
		if(!is_key_line(data + at, len, "token")) { memmove(data + n, data + at, len); n += len; }
		at += len;
	}
	data[n] = 0;
	return data;
}

/* Reading the registry from memory for xreg.h. */
typedef struct { const char *data; size_t size; } memory_t;

static uint32_t memory_read(void *ctx, uint64_t offset, void *buf, uint32_t len)
{
	const memory_t *m = ctx;
	if(offset >= m->size) return 0;
	if(offset + len > m->size) len = (uint32_t)(m->size - offset);
	memcpy(buf, m->data + offset, len);
	return len;
}

/* Each profile folder with what its localusername file holds, then what the
  * registry keeps about its users (gowithme_xreg_list): where the plugin looks
  * for a profile's name, without sign-in ids or passwords. */
static char *home_listing(void)
{
	char *out = malloc(REPORT_HOME_MAX);
	if(!out) return NULL;
	size_t n = 0;
	out[0] = 0;

	int fd;
	CellFsDirent ent;
	uint64_t nread = 0;
	if(cellFsOpendir(GOWITHME_HOME_DIR, &fd) == CELL_FS_SUCCEEDED)
	{
		while(cellFsReaddir(fd, &ent, &nread) == CELL_FS_SUCCEEDED && nread && n < REPORT_HOME_MAX / 2)
		{
			if(ent.d_name[0] == '.') continue;
			char path[128], name[GOWITHME_ACCOUNT_MAX * 2];
			size_t size;
			snprintf(path, sizeof(path), GOWITHME_HOME_DIR "/%s/localusername", ent.d_name);
			char *text = file_load(path, 256, &size);
			if(!text)           snprintf(name, sizeof(name), "missing");
			else if(!size)      snprintf(name, sizeof(name), "empty");
			else                snprintf(name, sizeof(name), "\"%s\"", text);
			free(text);
			n += (size_t)snprintf(out + n, REPORT_HOME_MAX - n, "%s localusername: %s\n", ent.d_name, name);
		}
		cellFsClosedir(fd);
	}
	else n += (size_t)snprintf(out + n, REPORT_HOME_MAX - n, GOWITHME_HOME_DIR ": cannot be read\n");

	size_t size;
	memory_t registry;
	registry.data = file_load(GOWITHME_XREG_FILE, 1024 * 1024, &size);
	registry.size = size;
	if(!registry.data)
	{
		snprintf(out + n, REPORT_HOME_MAX - n, "\n" GOWITHME_XREG_FILE ": cannot be read\n");
		return out;
	}
	n += (size_t)snprintf(out + n, REPORT_HOME_MAX - n, "\n" GOWITHME_XREG_FILE ", %u bytes:\n", (unsigned)size);
	gowithme_xreg_list(memory_read, &registry, registry.size, "/setting/user/", out + n, REPORT_HOME_MAX - n);
	free((void *)registry.data);
	return out;
}

int report_gather(report_file_t *files, int max)
{
	int count = 0;
	struct { const char *name; char *text; } all[] = {
		{ "status.txt",       file_tail(STATUS_FILE, REPORT_STATUS_MAX) },
		{ "gowithme.club.cfg", config_without_token() },
		{ "autoexec.bat",     file_tail(GOWITHME_AUTOEXEC_FILE, REPORT_LOADER_MAX) },
		{ "boot_plugins.txt", file_tail(BOOT_PLUGINS_FILE, REPORT_LOADER_MAX) },
		{ "open.jsonl",       file_tail(OPEN_FILE, REPORT_OPEN_MAX) },
		{ "queue.jsonl",      file_tail(GOWITHME_QUEUE_FILE, REPORT_QUEUE_MAX) },
		{ "home.txt",         home_listing() },
	};

	for(size_t i = 0; i < sizeof(all) / sizeof(all[0]); i++)
	{
		if(count < max) { files[count].name = all[i].name; files[count].text = all[i].text; count++; }
		else free(all[i].text);
	}
	return count;
}

void report_free(report_file_t *files, int count)
{
	for(int i = 0; i < count; i++) { free(files[i].text); files[i].text = NULL; }
}
