/* Detecting the running game.
 *
 * Works through the interface of the vsh plugin game_plugin: it returns both the Title ID
 * and a human-readable name, so PARAM.SFO does not need parsing.
 * The struct layout and NIDs are taken from webMAN MOD (GPLv3).
 *
 * None of this is linked statically: addresses are looked up at runtime,
 * see getNIDfunc in main.c.
 */

#ifndef GOWITHME_GAME_H
#define GOWITHME_GAME_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

#define GOWITHME_TITLE_ID_LEN 10 /* 9 characters + terminator */
#define GOWITHME_TITLE_LEN    64

/* Buffer filled by gameInfo: 0x114 bytes,
 * +0x04 is the Title ID, +0x14 is the name. */
#define GOWITHME_GAMEINFO_SIZE   0x114
#define GOWITHME_GAMEINFO_ID_OFF 0x04
#define GOWITHME_GAMEINFO_TT_OFF 0x14

typedef struct
{
	char title_id[GOWITHME_TITLE_ID_LEN];
	char title[GOWITHME_TITLE_LEN];
	/* Its process, 0 when vsh does not say: a game started again, and one that
	 * runs its next part as another program, keep the title and change this. */
	uint32_t process;
} gowithme_game_t;

/* Index of gameInfo in the game_plugin_interface method table. */
#define GOWITHME_GAMEINFO_VTABLE_INDEX 8

/* Our own programs, the installer (installer/) and the old status app
 * (title id GWMSTATS0, removed in 1.1.0 but possibly still installed on consoles),
 * are homebrew like any other, and detection sees them exactly as a game. Without
 * this exception a person who opened one of them to check whether the plugin
 * works would get a session on the server with the game "gowithme.club", as long
 * as they keep looking at it.
 *
 * GOWITHME_INSTALLER_TITLE_ID must match TITLE_ID in
 * installer/build.sh. */
#define GOWITHME_OWN_TITLE_ID       "GWMSTATS0"
#define GOWITHME_INSTALLER_TITLE_ID "GOWITHME0"

/* What is on the screen. "Unknown" is something running that vsh does not name:
 * a game still loading or already closing, a film, a PS1 disc. It is no session,
 * and it is not the XMB either: the disk may be busy with it. */
#define GOWITHME_ON_XMB     0
#define GOWITHME_IN_GAME    1
#define GOWITHME_IN_UNKNOWN (-1)

/* Returns GOWITHME_IN_GAME and fills out, or one of the other two. */
static int gowithme_get_game(gowithme_game_t *out)
{
	int (*GetCurrentRunningMode)(void);
	uint32_t (*GetGameProcessID)(void);
	int (*View_Find)(const char *);
	void *(*plugin_GetInterface)(int, int);

	out->title_id[0] = out->title[0] = 0;
	out->process = 0;

	GetCurrentRunningMode = getNIDfunc("vshmain", 0xEB757101);
	if(!GetCurrentRunningMode) return GOWITHME_ON_XMB;

	/* 0 means we are on the XMB. The check is required: while a PKG is being installed
	 * game_plugin is also found, and without it detection gives a false positive. */
	if(GetCurrentRunningMode() == 0) return GOWITHME_ON_XMB;

	GetGameProcessID = getNIDfunc("vshmain", 0x0624D3AE);
	if(GetGameProcessID) out->process = GetGameProcessID();

	View_Find = getNIDfunc("paf", 0xF21655F3);
	plugin_GetInterface = getNIDfunc("paf", 0x23AFB290);
	if(!View_Find || !plugin_GetInterface) return GOWITHME_IN_UNKNOWN;

	int view = View_Find("game_plugin");
	if(!view) return GOWITHME_IN_UNKNOWN;

	void **iface = (void **)plugin_GetInterface(view, 1);
	if(!iface) return GOWITHME_IN_UNKNOWN;

	int32_t (*gameInfo)(void *) = (int32_t (*)(void *))iface[GOWITHME_GAMEINFO_VTABLE_INDEX];
	if(!gameInfo) return GOWITHME_IN_UNKNOWN;

	char info[GOWITHME_GAMEINFO_SIZE];
	for(size_t i = 0; i < sizeof(info); i++) info[i] = 0;

	if(gameInfo(info) < 0) return GOWITHME_IN_UNKNOWN;

	gowithme_copy_str(out->title_id, sizeof(out->title_id), info + GOWITHME_GAMEINFO_ID_OFF);
	gowithme_copy_str(out->title,    sizeof(out->title),    info + GOWITHME_GAMEINFO_TT_OFF);

	/* A long name is cut by bytes, leaving no half a
	 * character at the end: it would go both to the server and into the notification. */
	gowithme_utf8_trim(out->title, out->title + gowithme_strlen(out->title));

	/* Our own programs do not count as a game: answer as for the XMB. */
	if(gowithme_strcmp(out->title_id, GOWITHME_OWN_TITLE_ID) == 0 ||
	   gowithme_strcmp(out->title_id, GOWITHME_INSTALLER_TITLE_ID) == 0)
	{
		out->title_id[0] = out->title[0] = 0;
		out->process = 0;
		return GOWITHME_ON_XMB;
	}

	return out->title_id[0] ? GOWITHME_IN_GAME : GOWITHME_IN_UNKNOWN;
}

#endif /* GOWITHME_GAME_H */
