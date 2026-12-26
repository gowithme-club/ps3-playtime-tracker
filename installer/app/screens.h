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
	SCREEN_HELP,            /* where to write, as QR codes */
	SCREEN_UPDATE,          /* a newer version waits: what changed */
	SCREEN_UPDATING,        /* it is being downloaded and put in place */
	SCREEN_CLAIM,           /* the profile open on the console is nobody's yet: its code and QR */
	SCREEN_REPORT,          /* the report from help: being sent, its code, or why it was not */
	SCREEN_SETTINGS         /* notifications on or off, link again, remove */
} screen_id_t;

typedef enum
{
	REPORT_SENDING,
	REPORT_SENT,            /* report_code is what support asks for */
	REPORT_OFFLINE,         /* the server could not be reached */
	REPORT_REFUSED          /* the server answered, but took no report */
} report_t;

/* Why SCREEN_FAILED is shown: the screen says what to do about it. */
typedef enum
{
	FAILURE_NONE,
	FAILURE_INSTALL,        /* the plugin did not get written */
	FAILURE_OFFLINE,        /* the server cannot be reached */
	FAILURE_REFUSED,        /* the server answered, but not with a code */
	FAILURE_UPDATE          /* the new version did not arrive whole or did not get written */
} failure_t;

#define WELCOME_PAGES 2

/* The rows of SCREEN_SETTINGS, top to bottom. */
enum { SETTING_POPUPS, SETTING_LINK_AGAIN, SETTING_REMOVE, SETTING_COUNT };
#define UPDATE_NOTES_MAX 4

typedef struct
{
	int lang;                    /* GOWITHME_LANG_* (lang.h) */
	int circle_enter;            /* confirm is ○ (Japanese consoles), cancel is ✕ */
	int hen;                     /* after a reboot HEN is turned on again */
	screen_id_t screen;
	int welcome_page;
	const char *version;

	int plugin_running;          /* the plugin is loaded in XMB and running */
	int new_version_waits;       /* what runs is the old version: the new one is on the disk */

	char code[8];                /* six digits */
	char pair_url[192];          /* where the QR code leads */
	char pair_address[96];       /* what to type by hand, "gowithme.club/ps3" */
	int seconds_left;            /* until the code changes */
	int retrying;                /* the last poll did not reach the server */

	char profile_url[192];       /* the owner's page; empty while unknown */

	failure_t failure;
	char failure_detail[48];     /* error code or HTTP status, for support */

	screen_id_t help_from;       /* where help was opened from and where to go back from it */

	char claim_name[64];         /* the console user whose profile SCREEN_CLAIM links */

	report_t report;             /* what SCREEN_REPORT shows */
	char report_code[8];

	/* What the linked screen shows about the profile open on the console, as the
	  * server's reply to the installer's heartbeat gives it. */
	int stats_known;             /* hours, games and trophies below are the server's */
	int hours, games, trophies;  /* recorded from this console */
	int sent_minutes;            /* since the plugin's last delivery; negative while unknown */
	int just_linked;             /* linked in this launch: the screen says once where history starts */

	/* A newer release, as the update screen and the header show it. */
	char update_version[16];     /* empty while none waits */
	int update_postponed;        /* the person chose "Later": the header offers it */
	const char *update_notes[UPDATE_NOTES_MAX];  /* what changed, from CHANGELOG.md, in English */
	int update_note_count;

	int popups;                  /* the plugin shows notifications in the XMB */
	int has_key;                 /* the console had a link before this code: Settings are there */
	int settings_row;            /* the row under the cursor on SCREEN_SETTINGS (SETTING_*) */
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

/* Whether help offers to send a report: only when opened from the linked-console
  * screen. */
int help_manages(const screen_state_t *state);

/* The firmware font a language needs under the Latin one, or NULL: Japanese,
  * Korean and Chinese. Chinese has no bold. */
const char *wide_font_file(int lang, int bold);

void draw_screen(canvas_t *c, const assets_t *assets, const screen_state_t *state);

#endif /* GOWITHME_SCREENS_H */
