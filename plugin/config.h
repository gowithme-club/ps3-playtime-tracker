/* Plugin configuration.
 *
 * Lives next to the plugin itself: /dev_hdd0/plugins/gowithme.club.cfg
 *
 *   token   = ...
 *   account = Player      # if the name on the server must differ from the profile
 *   popups  = true        # notifications in the XMB; false: work silently
 *   autostart = true      # registers itself in autoexec.bat; false: leave it alone
 *   host    = gowithme.club
 *   port    = 80
 *
 * Without the file or without a token the plugin makes no network requests at all:
 * an important property for something distributed by the community: until the person
 * enters a token themselves, nothing leaves the console at all.
 *
 * Parsing of lines is separate from file operations and is covered by a host test;
 * reading the file itself is not built under GOWITHME_HOST_TEST.
 */

#ifndef GOWITHME_CONFIG_H
#define GOWITHME_CONFIG_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

#define GOWITHME_CONFIG_FILE "/dev_hdd0/plugins/gowithme.club.cfg"

/* What the installer writes before it replaces the config (gowithme_config_recover). */
#define GOWITHME_CONFIG_TMP  GOWITHME_CONFIG_FILE ".tmp"

#define GOWITHME_TOKEN_MAX 128
#define GOWITHME_ACCOUNT_MAX 64
#define GOWITHME_HOST_MAX  96

typedef struct
{
	char     token[GOWITHME_TOKEN_MAX];
	char     account[GOWITHME_ACCOUNT_MAX];
	char     host[GOWITHME_HOST_MAX];
	uint16_t port;
	/* Whether to show notifications in the XMB. Yes by default: a person who installed
	 * the plugin should see that it is alive without looking into status.txt. */
	int      popups;
	/* Whether to append itself to autoexec.bat after the first successful response
	 * from the server. Whoever does not need autostart or has their own plugin load
	 * order sets false, and the file stays untouched. */
	int      autostart;
	int      valid;
} gowithme_config_t;

static void gowithme_cfg_defaults(gowithme_config_t *c)
{
	c->token[0] = 0;
	c->account[0] = 0;
	gowithme_copy_str(c->host, sizeof(c->host), "gowithme.club");
	c->port = 80;
	c->popups = 1;
	c->autostart = 1;
	c->valid = 0;
}

/* Trimming spaces and quotes at the edges of a value. */
static void gowithme_trim(char *s)
{
	char *b = s;
	while(*b == ' ' || *b == '\t' || *b == '"') b++;

	char *e = b;
	while(*e) e++;
	while(e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' ||
	                e[-1] == '\n' || e[-1] == '"')) e--;
	*e = 0;

	if(b != s) { char *d = s; while(*b) *d++ = *b++; *d = 0; }
}

/* Case-insensitive comparison: people write true, True and TRUE in a config. */
static int gowithme_strcmp_ci(const char *a, const char *b)
{
	for(;; a++, b++)
	{
		char x = *a, y = *b;

		if(x >= 'A' && x <= 'Z') x = (char)(x + 32);
		if(y >= 'A' && y <= 'Z') y = (char)(y + 32);

		if(x != y) return (int)((unsigned char)x - (unsigned char)y);
		if(!x) return 0;
	}
}

/* true/false, yes/no, on/off, 1/0. An unclear value leaves things as they were:
 * a typo in the config must not silently turn off what the person did not ask for. */
static int gowithme_cfg_bool(const char *val, int fallback)
{
	if(gowithme_strcmp_ci(val, "true") == 0 || gowithme_strcmp_ci(val, "yes") == 0 ||
	   gowithme_strcmp_ci(val, "on")   == 0 || gowithme_strcmp(val, "1") == 0) return 1;

	if(gowithme_strcmp_ci(val, "false") == 0 || gowithme_strcmp_ci(val, "no") == 0 ||
	   gowithme_strcmp_ci(val, "off")   == 0 || gowithme_strcmp(val, "0") == 0) return 0;

	return fallback;
}

/* Parsing one line of the form "key = value". Comments with # and ; are ignored. */
static void gowithme_cfg_line(gowithme_config_t *c, char *line)
{
	while(*line == ' ' || *line == '\t') line++;
	if(!*line || *line == '#' || *line == ';') return;

	char *eq = line;
	while(*eq && *eq != '=') eq++;
	if(!*eq) return;

	*eq = 0;
	char *key = line, *val = eq + 1;

	gowithme_trim(key);
	gowithme_trim(val);

	if(gowithme_strcmp(key, "token") == 0)     gowithme_copy_str(c->token, sizeof(c->token), val);
	else if(gowithme_strcmp(key, "account") == 0) gowithme_copy_str(c->account, sizeof(c->account), val);
	else if(gowithme_strcmp(key, "popups") == 0) c->popups = gowithme_cfg_bool(val, c->popups);
	else if(gowithme_strcmp(key, "autostart") == 0) c->autostart = gowithme_cfg_bool(val, c->autostart);
	else if(gowithme_strcmp(key, "host") == 0) gowithme_copy_str(c->host,  sizeof(c->host),  val);
	else if(gowithme_strcmp(key, "port") == 0)
	{
		uint32_t p = 0;
		for(const char *q = val; *q >= '0' && *q <= '9'; q++) p = p * 10 + (uint32_t)(*q - '0');
		if(p > 0 && p < 65536) c->port = (uint16_t)p;
	}
}

/* Adopts a config just read from the file if it has a different
 * token. Returns 1 if adopted. With the same token only popups is taken: the
 * installer's Settings switches it while the plugin runs.
 *
 * The file is re-read every poll cycle (main.c): the token is entered after
 * the plugin has loaded, and a new binding replaces it with another. A read
 * without a token (no file, empty, being rewritten right now) does not touch the working
 * config. The same token changes nothing either: that is how we see that the file
 * is the same as before.
 *
 * Fields are copied one by one: the compiler turns whole-struct assignment
 * into memcpy, and libc is not linked into the plugin. */
static int gowithme_cfg_adopt(gowithme_config_t *held, const gowithme_config_t *fresh)
{
	if(!fresh->token[0]) return 0;
	if(gowithme_strcmp(fresh->token, held->token) == 0)
	{
		held->popups = fresh->popups;
		return 0;
	}

	gowithme_copy_str(held->token, sizeof(held->token), fresh->token);
	gowithme_copy_str(held->account, sizeof(held->account), fresh->account);
	gowithme_copy_str(held->host, sizeof(held->host), fresh->host);
	held->port = fresh->port;
	held->popups = fresh->popups;
	held->autostart = fresh->autostart;
	held->valid = 1;

	return 1;
}

#ifndef GOWITHME_HOST_TEST

#include <cell/cell_fs.h>

/* The installer replaces the config in three steps: it writes a temporary file,
 * deletes the config and renames the temporary file into its place. Power lost
 * between the last two leaves no config, and with it no token, while the
 * temporary file is the config, complete: it takes the place. Complete means it
 * ends with a line break, which the installer always writes last. A temporary
 * file beside a config is a leftover and is not looked at.
 *
 * Called at a start only, the plugin's or the installer's: during a run the
 * installer may be between those steps. */
static void gowithme_config_recover(void)
{
	CellFsStat st;
	int fd;
	uint64_t pos = 0, got = 0;
	char last = 0;

	if(cellFsStat(GOWITHME_CONFIG_FILE, &st) == CELL_FS_SUCCEEDED) return;
	if(cellFsStat(GOWITHME_CONFIG_TMP, &st) != CELL_FS_SUCCEEDED || st.st_size == 0) return;
	if(cellFsOpen(GOWITHME_CONFIG_TMP, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return;

	int whole = cellFsLseek(fd, (int64_t)st.st_size - 1, CELL_FS_SEEK_SET, &pos) == CELL_FS_SUCCEEDED &&
	            cellFsRead(fd, &last, 1, &got) == CELL_FS_SUCCEEDED && got == 1 && last == '\n';
	cellFsClose(fd);

	if(whole) cellFsRename(GOWITHME_CONFIG_TMP, GOWITHME_CONFIG_FILE);
}

static int gowithme_config_load(gowithme_config_t *c)
{
	int fd;
	uint64_t got = 0;
	char buf[512];

	gowithme_cfg_defaults(c);

	if(cellFsOpen(GOWITHME_CONFIG_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return 0;

	int ret = cellFsRead(fd, buf, sizeof(buf) - 1, &got);
	cellFsClose(fd);

	if(ret != CELL_FS_SUCCEEDED || got == 0) return 0;
	buf[got] = 0;

	char *line = buf;
	while(*line)
	{
		char *nl = line;
		while(*nl && *nl != '\n') nl++;

		int last = (*nl == 0);
		*nl = 0;
		gowithme_cfg_line(c, line);

		if(last) break;
		line = nl + 1;
	}

	c->valid = (c->token[0] != 0);
	return c->valid;
}

/* Re-reads the file and adopts it if the token in it is different. */
static int gowithme_config_refresh(gowithme_config_t *held)
{
	gowithme_config_t fresh;

	gowithme_config_load(&fresh);

	return gowithme_cfg_adopt(held, &fresh);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CONFIG_H */
