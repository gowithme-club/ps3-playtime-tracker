/* What the installer shows: one screen at a time, in the console's language
  * (texts.h), English where there is no translation. The screens are the same as in the Switch installer
  * (switch-playtime-tracker/installer/source/screens.cpp), with PlayStation buttons.
 *
  * Like canvas.h, nothing console-specific: screen snapshots are built on a computer.
 */

#ifndef GOWITHME_SCREENS_H
#define GOWITHME_SCREENS_H

#include "canvas.h"
#include "lang.h"

/* The buffers a screen fills a translated template into: the pairing line with
  * pair_address, and the support code with failure_detail. tests/lang_test.c
  * checks that the longest of each fits in every language. */
#define SCREEN_TEXT_MAX       256
#define SCREEN_SHORT_TEXT_MAX 96

typedef enum
{
	SCREEN_WELCOME,         /* what this is, for a console not yet linked */
	SCREEN_INSTALLING,      /* the plugin is being copied to disk */
	SCREEN_CONNECTING,      /* asking the server for a code */
	SCREEN_PAIRING,         /* the code and its QR */
	SCREEN_LINKED,          /* the console has a key */
	SCREEN_CONFIRM_REMOVE,
	SCREEN_REMOVED,
	SCREEN_FAILED,
	SCREEN_HELP             /* where to write, as QR codes */
} screen_id_t;

/* Why SCREEN_FAILED is shown: the screen says what to do about it. */
typedef enum
{
	FAILURE_NONE,
	FAILURE_INSTALL,        /* the plugin did not get written */
	FAILURE_OFFLINE,        /* the server cannot be reached */
	FAILURE_REFUSED         /* the server answered, but not with a code */
} failure_t;

#define WELCOME_PAGES 2

typedef struct
{
	int lang;                    /* GOWITHME_LANG_* (lang.h) */
	int circle_enter;            /* confirm is ○ (Japanese consoles), cancel is ✕ */
	int hen;                     /* after a reboot HEN is turned on again */
	screen_id_t screen;
	int welcome_page;
	const char *version;

	int plugin_running;          /* the plugin is loaded in XMB and running */

	char code[8];                /* six digits */
	char pair_url[192];          /* where the QR code leads */
	char pair_address[96];       /* what to type by hand, "gowithme.club/ps3" */
	int seconds_left;            /* until the code changes */
	int retrying;                /* the last poll did not reach the server */

	char profile_url[192];       /* the owner's page; empty while unknown */

	failure_t failure;
	char failure_detail[48];     /* error code or HTTP status, for support */

	screen_id_t help_from;       /* where help was opened from and where to go back from it */
} screen_state_t;

typedef struct
{
	font_t regular, bold;
	/* Under regular and bold for Japanese, Korean and Chinese (their fallback). */
	font_t wide_regular, wide_bold;
	image_t wordmark;
	/* Services that help leads to, with their own marks. */
	image_t telegram, discord, github;
} assets_t;

/* Whether help offers to pair again and remove the plugin: only when opened from the
  * linked-console screen. */
int help_manages(const screen_state_t *state);

/* The firmware font a language needs under the Latin one, or NULL: Japanese,
  * Korean and Chinese. Chinese has no bold. */
const char *wide_font_file(int lang, int bold);

void draw_screen(canvas_t *c, const assets_t *assets, const screen_state_t *state);

#endif /* GOWITHME_SCREENS_H */
