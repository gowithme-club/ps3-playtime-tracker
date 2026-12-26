/* Status file: what the plugin is doing right now.
 *
 * The plugin leaves no other traces on the console: whether it is alive, whether a trophy got through, what
 * the server answered: all of it must be readable in a second.
 *
 * Hence the format: `key = value`, as in gowithme.club.cfg. Parsed in three
 * lines and read by a person straight over FTP, without any app.
 * The old status screen app (removed in 1.1.0) drew exactly these fields on the TV.
 *
 * The file is rewritten whole every poll cycle. The updated field is the sign
 * of life: if it lags by more than a cycle, a minute, the thread is not running.
 *
 * Values are ASCII only. The file was read by that PS3 app, and a font with Cyrillic
 * would not appear there soon; it drew its own labels.
 *
 * The token does not get here. The file is visible over FTP and shown on screen:
 * we write only the fact that it is set.
 */

#ifndef GOWITHME_STATUS_H
#define GOWITHME_STATUS_H

#include <cell/cell_fs.h>
#include <stdint.h>
#include <stddef.h>

#include "version.h"
#include "json.h"
#include "clock.h"
#include "config.h"
#include "queue.h"
#include "session.h"
#include "account.h"
#include "lang.h"
#include "system.h"
#include "trophy_cache.h"
#include "memory.h"
#include "unlinked.h"

#define GOWITHME_STATUS_FILE GOWITHME_QUEUE_DIR "/status.txt"

/* Game titles can be long, plus a dozen and a half short fields. */
#define GOWITHME_STATUS_MAX 1024

typedef struct
{
	/* A raw tick, like start_tick of a session, not a ready stamp. The start moment
	 * comes before the first server response, that is, before the clock correction
	 * is learned, and a ready stamp would stay raw forever. On a console
	 * running a minute fast this gave started later than updated: a start time
	 * in the future relative to the last write. The correction is added on output,
	 * when it is already known. */
	uint64_t started_tick;

	char hb_at[GOWITHME_ISO_LEN];
	int  hb_code;

	char sess_at[GOWITHME_ISO_LEN];
	int  sess_code;

	char trop_at[GOWITHME_ISO_LEN];
	int  trop_code;
	char trop_set[GOWITHME_TROPHY_SET_ID_MAX];
} gowithme_status_t;

static gowithme_status_t gowithme_status;
static char gowithme_status_body[GOWITHME_STATUS_MAX];

/* Marks of the latest uploads. Set where the upload happens: otherwise the status
 * would have to be assembled from return values through three
 * levels of calls. */
static void gowithme_status_hb(int code)
{
	gowithme_iso_from_tick(gowithme_status.hb_at, gowithme_tick_now());
	gowithme_status.hb_code = code;
}

static void gowithme_status_sessions(int code)
{
	gowithme_iso_from_tick(gowithme_status.sess_at, gowithme_tick_now());
	gowithme_status.sess_code = code;
}

static void gowithme_status_trophies(int code, const char *set_id)
{
	gowithme_iso_from_tick(gowithme_status.trop_at, gowithme_tick_now());
	gowithme_status.trop_code = code;
	gowithme_copy_str(gowithme_status.trop_set, sizeof(gowithme_status.trop_set), set_id);
}

/* A value in one line. Control characters are replaced with a space: a game title
 * contains a real line break (the PS3 wraps a long name in PARAM.SFO
 * so that it lies in two lines on the XMB: "Uncharted 3: Drake's Deception\nGame
 * of the Year"), and it must not be written raw, or the file would fall apart into two fields. */
static char *gowithme_status_value(char *p, const char *end, const char *src)
{
	while(*src && p < end - 1)
	{
		unsigned char c = (unsigned char)*src++;
		*p++ = (c < 0x20) ? ' ' : (char)c;
	}
	*p = 0;
	return p;
}

static char *gowithme_status_key(char *p, const char *end, const char *key)
{
	p = gowithme_lit(p, end, key);
	return gowithme_lit(p, end, " = ");
}

/* A signed response code: the plugin's own codes are negative (http.h), and without
 * the sign "no connection" (-3) would be read as 18446744073709551613. */
static char *gowithme_status_code(char *p, const char *end, int code)
{
	if(code < 0)
	{
		p = gowithme_lit(p, end, "-");
		return gowithme_u64(p, end, (uint64_t)(-(int64_t)code));
	}

	return gowithme_u64(p, end, (uint64_t)code);
}

/* A stamp or a dash if the event has not happened yet. */
static char *gowithme_status_stamp(char *p, const char *end, const char *iso)
{
	return gowithme_lit(p, end, iso[0] ? iso : "-");
}

static void gowithme_status_write(const gowithme_config_t *cfg, const gowithme_session_t *s,
                             int net_ready)
{
	char *p = gowithme_status_body;
	const char *end = gowithme_status_body + sizeof(gowithme_status_body);
	char now[GOWITHME_ISO_LEN];
	char account[GOWITHME_ACCOUNT_MAX];
	int fd;
	uint64_t written = 0;

	gowithme_iso_from_tick(now, gowithme_tick_now());

	/* The profile name is determined here too, every cycle. It used to come here as
	 * a snapshot taken when the plugin loaded, and after a profile switch the status
	 * showed whoever signed in first while trophies were already going out from another.
	 * This is exactly the field by which such a mismatch is caught, so it must not
	 * lie. The rule is the same as for sessions and trophies: an explicit name from the config
	 * wins (see account.h).
	 *
	 * A dash instead of a name is also a reading: it means there is no current profile
	 * (the user selection screen), and the trophy sweep is idle at that time. */
	if(cfg->account[0]) gowithme_copy_str(account, sizeof(account), cfg->account);
	else gowithme_account_detect(account, sizeof(account));

	p = gowithme_status_key(p, end, "version");
	p = gowithme_lit(p, end, GOWITHME_VERSION);

	p = gowithme_status_key(p, end, "\nupdated");
	p = gowithme_lit(p, end, now);

	p = gowithme_status_key(p, end, "\nstarted");
	if(gowithme_status.started_tick)
	{
		char started[GOWITHME_ISO_LEN];
		gowithme_iso_from_tick(started, gowithme_tick_correct(gowithme_status.started_tick));
		p = gowithme_lit(p, end, started);
	}
	else p = gowithme_lit(p, end, "-");

	/* The system language as the setting gives it, and the one the notifications
	 * use: "7 ru". */
	p = gowithme_status_key(p, end, "\nlanguage");
	p = gowithme_status_code(p, end, gowithme_lang_code);
	p = gowithme_lit(p, end, " ");
	p = gowithme_lit(p, end, gowithme_lang_tags[gowithme_lang]);

	/* The console's name as the heartbeat carries it. */
	p = gowithme_status_key(p, end, "\nconsole");
	p = gowithme_status_value(p, end, gowithme_sys_name[0] ? gowithme_sys_name : "-");

	/* What vsh has left with the plugin at rest (memory.h): when games stop
	 * starting, this is the first thing to look at. */
	p = gowithme_status_key(p, end, "\nmemory");
	p = gowithme_u64(p, end, gowithme_memory_left / 1024);
	p = gowithme_lit(p, end, " KB");

	p = gowithme_status_key(p, end, "\naccount");
	p = gowithme_status_value(p, end, account[0] ? account : "-");

	p = gowithme_status_key(p, end, "\nserver");
	p = gowithme_status_value(p, end, cfg->host[0] ? cfg->host : "-");
	p = gowithme_lit(p, end, ":");
	p = gowithme_u64(p, end, (uint64_t)cfg->port);

	/* Not the token itself, only the fact. */
	p = gowithme_status_key(p, end, "\ntoken");
	p = gowithme_lit(p, end, !net_ready ? "missing" : gowithme_unlinked ? "refused" : "set");

	p = gowithme_status_key(p, end, "\nclock");
	if(gowithme_clock_synced)
	{
		int64_t off = gowithme_clock_offset / 1000000;
		p = gowithme_lit(p, end, off < 0 ? "-" : "+");
		p = gowithme_u64(p, end, (uint64_t)(off < 0 ? -off : off));
		p = gowithme_lit(p, end, "s");
	}
	else p = gowithme_lit(p, end, "not synced");

	p = gowithme_status_key(p, end, "\ngame");
	if(s->active)
	{
		p = gowithme_status_value(p, end, s->title_id);
		p = gowithme_lit(p, end, " ");
		p = gowithme_status_value(p, end, s->title);
	}
	else p = gowithme_lit(p, end, "-");

	p = gowithme_status_key(p, end, "\nsince");
	if(s->active)
	{
		char started[GOWITHME_ISO_LEN];
		gowithme_iso_from_tick(started, gowithme_session_start(s));
		p = gowithme_lit(p, end, started);
	}
	else p = gowithme_lit(p, end, "-");

	/* Next, what the server answered and when. These three lines are what it was all for. */
	p = gowithme_status_key(p, end, "\nheartbeat");
	p = gowithme_status_stamp(p, end, gowithme_status.hb_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.hb_code);

	p = gowithme_status_key(p, end, "\nsessions");
	p = gowithme_status_stamp(p, end, gowithme_status.sess_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.sess_code);

	p = gowithme_status_key(p, end, "\ntrophies");
	p = gowithme_status_stamp(p, end, gowithme_status.trop_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.trop_code);
	p = gowithme_lit(p, end, " ");
	p = gowithme_lit(p, end, gowithme_status.trop_set[0] ? gowithme_status.trop_set : "-");

	p = gowithme_status_key(p, end, "\nqueue");
	p = gowithme_u64(p, end, gowithme_queue_size());

	/* How many sets are already parsed and are not re-read, and how many still
	 * wait to go, as of the last scan on the XMB. */
	p = gowithme_status_key(p, end, "\nsets");
	p = gowithme_u64(p, end, (uint64_t)gowithme_trophy_cache.count);
	p = gowithme_status_key(p, end, "\nsets_waiting");
	p = gowithme_u64(p, end, (uint64_t)gowithme_trophy_waiting);

	p = gowithme_lit(p, end, "\n");

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777); /* already exists: returns an error, that is fine */

	if(cellFsOpen(GOWITHME_STATUS_FILE,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return;

	cellFsWrite(fd, gowithme_status_body, (uint64_t)(p - gowithme_status_body), &written);
	cellFsClose(fd);
}

#endif /* GOWITHME_STATUS_H */
