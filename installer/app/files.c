#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cell/cell_fs.h>

#include "config.h"
#include "autostart.h"
#include "migrate.h"

#include "files.h"

#define OWN_DIR          "/dev_hdd0/game/" TITLE_ID "/USRDIR"
#define PLUGIN_SOURCE    OWN_DIR "/gowithme.club.sprx"
#define PROFILE_FILE     OWN_DIR "/profile.txt"
#define PLUGINS_DIR      "/dev_hdd0/plugins"
#define PLUGIN_TMP       PLUGINS_DIR "/gowithme.club.tmp"
#define CONFIG_TMP       PLUGINS_DIR "/gowithme.club.cfg.tmp"

#define CONFIG_MAX 2048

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
static int is_token_line(const char *line, size_t len)
{
	size_t i = 0;
	while(i < len && (line[i] == ' ' || line[i] == '\t')) i++;
	if(len - i < 5 || strncmp(line + i, "token", 5) != 0) return 0;
	for(i += 5; i < len && (line[i] == ' ' || line[i] == '\t'); i++);
	return i < len && line[i] == '=';
}

int token_write(const char *token)
{
	static char out[CONFIG_MAX + 256];
	size_t size, n = 0;

	char *old = file_load(GOWITHME_CONFIG_FILE, CONFIG_MAX, &size);

	if(token[0]) n = (size_t)snprintf(out, sizeof(out), "token = %s\r\n", token);

	for(size_t i = 0; old && i < size; )
	{
		size_t start = i;
		while(i < size && old[i] != '\n') i++;
		if(i < size) i++;

		size_t len = i - start;
		if(is_token_line(old + start, len)) continue;
		if(n + len >= sizeof(out)) break;
		memcpy(out + n, old + start, len);
		n += len;
	}
	free(old);

	cellFsMkdir(PLUGINS_DIR, 0777);
	if(n == 0) { cellFsUnlink(GOWITHME_CONFIG_FILE); return 0; }
	return file_replace(GOWITHME_CONFIG_FILE, CONFIG_TMP, out, n);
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
