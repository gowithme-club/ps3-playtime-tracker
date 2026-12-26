/* gowithme.club for PS3: the program from the package, installed on a console with
  * HEN or CFW and opened from the XMB.
 *
  * Puts the plugin it carries in place, starts it without
  * a reboot and pairs the console with a code and a QR code, like the installer for
  * Switch (switch-playtime-tracker/installer/source/main.cpp). It writes the key
  * the server issues into the plugin's config, and the load line into
  * webMAN's autoexec.bat. Opened again, it updates the plugin and shows whom
  * the console is linked to.
 *
  * The PSID is read only for an anonymous console identifier and goes to the
  * server as a hash (plugin/console_id.h): neither it nor the identifier
  * is shown on screen.
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/process.h>
#include <sys/timer.h>
#include <sys/sys_time.h>
#include <sys/syscall.h>

#include <cell/sysmodule.h>
#include <cell/cell_fs.h>
#include <cell/gcm.h>
#include <cell/pad.h>
#include <sysutil/sysutil_common.h>
#include <sysutil/sysutil_sysparam.h>

#include "console_id.h"
#include "sha256.h"
#include "system.h"
#include "version.h"

#include "files.h"
#include "loader.h"
#include "bodies.h"
#include "net.h"
#include "screens.h"

SYS_PROCESS_PARAM(1001, 0x40000)

#define OWN_DIR   "/dev_hdd0/game/" TITLE_ID "/USRDIR"
#define FONT_DIR  "/dev_flash/data/font"

/* How long a code lives on the server (PAIRING_TTL_MS in src/device-pairing.js);
  * when it runs out, we ask for a new one. */
#define CODE_LIFETIME 600

/* How often a linked console asks the server about the profile open on it:
  * while that profile waits to be linked, and once it is. */
#define CLAIM_POLL_SECONDS  5
#define LINKED_POLL_SECONDS 30

#define CB_SIZE   0x10000
#define HOST_SIZE (1024 * 1024)
#define PAD_PORTS CELL_PAD_MAX_PORT_NUM

/* ---------- screen ---------- */

static uint32_t width, height;
static uint32_t *buffer[2];       /* in GPU memory */
static uint32_t *frame;           /* we draw here: reading video memory is slow for the CPU */
static int back;
static int flip_pending;
static volatile int quit;

static assets_t assets;
static screen_state_t state;

static void on_sysutil(uint64_t status, uint64_t param, void *userdata)
{
	(void)param; (void)userdata;
	if(status == CELL_SYSUTIL_REQUEST_EXITGAME) quit = 1;
}

/* As in the SDK's gcm/basic sample: libgcm, video output at the current
  * resolution, two buffers in local memory. */
static int video_init(void)
{
	CellVideoOutState out;
	CellVideoOutResolution resolution;
	CellVideoOutConfiguration config;
	CellGcmConfig gcm;

	void *host = memalign(1024 * 1024, HOST_SIZE);
	if(!host) return 0;
	if(cellGcmInit(CB_SIZE, HOST_SIZE, host) != CELL_OK) return 0;
	if(cellVideoOutGetState(CELL_VIDEO_OUT_PRIMARY, 0, &out) != CELL_OK) return 0;
	if(cellVideoOutGetResolution(out.displayMode.resolutionId, &resolution) != CELL_OK) return 0;

	width = resolution.width;
	height = resolution.height;

	memset(&config, 0, sizeof(config));
	config.resolutionId = out.displayMode.resolutionId;
	config.format = CELL_VIDEO_OUT_BUFFER_COLOR_FORMAT_X8R8G8B8;
	config.pitch = width * 4;
	if(cellVideoOutConfigure(CELL_VIDEO_OUT_PRIMARY, &config, NULL, 0) != CELL_OK) return 0;

	cellGcmSetFlipMode(CELL_GCM_DISPLAY_VSYNC);
	cellGcmGetConfiguration(&gcm);

	uint32_t size = width * 4 * height;
	uint32_t base = ((uint32_t)gcm.localAddress + 63) & ~63u;
	if(gcm.localSize < 2 * size + 64) return 0;

	for(int i = 0; i < 2; i++)
	{
		uint32_t offset = 0;
		buffer[i] = (uint32_t *)(base + (uint32_t)i * size);
		if(cellGcmAddressToOffset(buffer[i], &offset) != CELL_OK) return 0;
		if(cellGcmSetDisplayBuffer((uint8_t)i, offset, width * 4, width, height) != CELL_OK) return 0;
	}

	frame = memalign(128, size);
	return frame != NULL;
}

static void render(void)
{
	canvas_t canvas;
	canvas_fit(&canvas, frame, (int)width, (int)height, (int)width);
	draw_screen(&canvas, &assets, &state);
}

/* Waiting for the frame flip has a limit: a stuck one must not keep the program
  * from exiting. */
static void flip_wait(void)
{
	for(int i = 0; i < 3300 && cellGcmGetFlipStatus() != 0; i++) sys_timer_usleep(300);
}

static void present(void)
{
	if(flip_pending) flip_wait();
	cellGcmResetFlipStatus();
	flip_pending = 0;

	/* Every flip carries the whole frame: a screenshot from the in-game XMB leaves
	  * a display buffer black, and a copy made only when the screen changes would
	  * keep showing it, or flicker between the two buffers. */
	memcpy(buffer[back], frame, width * height * 4);

	if(cellGcmSetFlip(gCellGcmCurrentContext, (uint8_t)back) != CELL_OK) { sys_timer_usleep(16000); return; }
	cellGcmFlush(gCellGcmCurrentContext);
	cellGcmSetWaitFlip(gCellGcmCurrentContext);
	flip_pending = 1;
	back ^= 1;
}

/* The screen shown before a long step: a request to the server or copying
  * holds the program, and without this the previous one would stay on screen. */
static void show_now(screen_id_t screen)
{
	state.screen = screen;
	render();
	present();
	present();
}

/* ---------- buttons ---------- */

enum { KEY_CONFIRM = 1, KEY_BACK = 2, KEY_TRIANGLE = 4, KEY_SQUARE = 8, KEY_LEFT = 16, KEY_RIGHT = 32, KEY_R1 = 64,
       KEY_UP = 128, KEY_DOWN = 256 };

static uint32_t held[PAD_PORTS];

/* Pressed since last time: the gamepad answers with empty data while nothing has
  * changed, so we remember what was held. */
static int pad_pressed(void)
{
	static CellPadData data;
	int keys = 0;

	for(uint32_t port = 0; port < PAD_PORTS; port++)
	{
		if(cellPadGetData(port, &data) != CELL_OK || data.len == 0) continue;

		uint32_t now = (uint32_t)data.button[CELL_PAD_BTN_OFFSET_DIGITAL1] << 8 |
		               data.button[CELL_PAD_BTN_OFFSET_DIGITAL2];
		uint32_t down = now & ~held[port];
		held[port] = now;

		uint32_t cross = CELL_PAD_CTRL_CROSS, circle = CELL_PAD_CTRL_CIRCLE;
		if(down & (state.circle_enter ? circle : cross)) keys |= KEY_CONFIRM;
		if(down & (state.circle_enter ? cross : circle)) keys |= KEY_BACK;
		if(down & CELL_PAD_CTRL_TRIANGLE)    keys |= KEY_TRIANGLE;
		if(down & CELL_PAD_CTRL_SQUARE)      keys |= KEY_SQUARE;
		if(down & CELL_PAD_CTRL_R1)          keys |= KEY_R1;
		if(down & CELL_PAD_CTRL_LEFT << 8)   keys |= KEY_LEFT;
		if(down & CELL_PAD_CTRL_RIGHT << 8)  keys |= KEY_RIGHT;
		if(down & CELL_PAD_CTRL_UP << 8)     keys |= KEY_UP;
		if(down & CELL_PAD_CTRL_DOWN << 8)   keys |= KEY_DOWN;
	}
	return keys;
}

/* ---------- install and pairing ---------- */

static settings_t settings;
static pairing_t pairing;
static char device_name[CELL_SYSUTIL_SYSTEMPARAM_NICKNAME_SIZE];
static uint64_t code_started, next_poll, next_check, next_refresh;
static int linking_again;         /* a linked console is getting another code */
static update_t update;
static int update_offered;        /* the update screen has been shown this launch */
static screen_id_t update_from;   /* where "Later" goes back to */
static screen_id_t settings_from; /* where Settings go back to: the linked screen or the code */

static uint64_t now_seconds(void)
{
	return sys_time_get_system_time() / 1000000;
}

/* detail: a code for support, what exactly failed. */
static void fail(failure_t failure, const char *detail_format, int code)
{
	state.failure = failure;
	snprintf(state.failure_detail, sizeof(state.failure_detail), detail_format, code);
	state.screen = SCREEN_FAILED;
}

static void check_plugin(void)
{
	state.plugin_running = plugin_slot() >= 0;
}

static int home_server(void)
{
	return strcmp(settings.host, "gowithme.club") != 0 || settings.port != 80;
}

/* Where a code is entered: the site, or a home server (host and port in the
  * config), which opens its own page. */
static void code_addresses(const char *code)
{
	if(home_server())
	{
		char address[128];
		if(settings.port == 80) snprintf(address, sizeof(address), "%s", settings.host);
		else                    snprintf(address, sizeof(address), "%s:%u", settings.host, settings.port);
		snprintf(state.pair_url, sizeof(state.pair_url), "http://%s/ps3?code=%s", address, code);
		snprintf(state.pair_address, sizeof(state.pair_address), "%s/ps3", address);
	}
	else
	{
		snprintf(state.pair_url, sizeof(state.pair_url), "https://gowithme.club/ps3?code=%s", code);
		snprintf(state.pair_address, sizeof(state.pair_address), "gowithme.club/ps3");
	}
	snprintf(state.code, sizeof(state.code), "%s", code);
}

/* Whether release a is newer than b: "1.10.0" is, than "1.9.3". */
static int version_newer(const char *a, const char *b)
{
	for(int part = 0; part < 3; part++)
	{
		const long x = strtol(a, (char **)&a, 10), y = strtol(b, (char **)&b, 10);
		if(x != y) return x > y;
		if(*a == '.') a++;
		if(*b == '.') b++;
	}
	return 0;
}

static void begin_pairing(void);

/* What the server says about the profile open on a linked console: whose it is
  * and what it has recorded here, a code when it is nobody's yet, and whether a
  * newer release is out. Moves between the linked screen and the profile's code. */
static void refresh_console(void)
{
	console_reply_t reply;
	char account[sizeof(state.claim_name)], account_id[CONSOLE_PROFILE_ID_MAX];
	static console_profile_t profiles[CONSOLE_PROFILES_MAX];
	const int shown = state.screen == SCREEN_LINKED || state.screen == SCREEN_CLAIM;

	state.sent_minutes = sent_minutes();
	foreground_account(&settings, account, sizeof(account), account_id, sizeof(account_id));
	const int count = console_profiles(&settings, profiles, CONSOLE_PROFILES_MAX);

	int status = console_heartbeat(&settings, account, account_id, profiles, count, gowithme_console_id,
	                               gowithme_sys_firmware, gowithme_sys_cfw, &reply);
	state.retrying = status != 200 && state.screen == SCREEN_CLAIM;
	next_refresh = now_seconds() + (state.screen == SCREEN_CLAIM ? CLAIM_POLL_SECONDS : LINKED_POLL_SECONDS);

	/* Unlinked on the site: the screen of a linked console would lie, and what is
	  * left to do is another code. Settings stay within reach, to remove the tracker. */
	if(status == 401 && shown && !state.just_linked)
	{
		linking_again = 1;
		begin_pairing();
		return;
	}
	if(status != 200) return;

	state.stats_known = reply.recorded;
	state.hours = (int)(reply.seconds / 3600);
	state.games = reply.games;
	state.trophies = reply.trophies;

	if(reply.unclaimed && strlen(reply.code) == 6)
	{
		code_addresses(reply.code);
		snprintf(state.claim_name, sizeof(state.claim_name), "%s", account);
		if(shown) state.screen = SCREEN_CLAIM;
		next_refresh = now_seconds() + CLAIM_POLL_SECONDS;
	}
	else
	{
		if(reply.profile_url[0]) snprintf(state.profile_url, sizeof(state.profile_url), "%s", reply.profile_url);
		if(state.screen == SCREEN_CLAIM) state.screen = SCREEN_LINKED;
	}

	/* A newer release: what changed comes in a second request, once. */
	if(reply.latest[0] && !state.update_version[0] && version_newer(reply.latest, GOWITHME_VERSION) &&
	   update_check(&settings, GOWITHME_VERSION, &update) == 200 && version_newer(update.version, GOWITHME_VERSION))
	{
		snprintf(state.update_version, sizeof(state.update_version), "%s", update.version);
		for(int i = 0; i < update.note_count && i < UPDATE_NOTES_MAX; i++) state.update_notes[i] = update.notes[i];
		state.update_note_count = update.note_count < UPDATE_NOTES_MAX ? update.note_count : UPDATE_NOTES_MAX;
	}
}

/* Downloads the new version through the server, checks it against the SHA-256
  * the release names, puts its files over the program's own and starts the new
  * program: that one installs its plugin. */
static void run_update(void)
{
	unsigned char *data = NULL;

	state.screen = SCREEN_UPDATING;
	render();
	present();
	present();

	int status = update_fetch(&settings, &update, &data);
	if(status != 200)
	{
		if(status < 0) fail(FAILURE_UPDATE, "net %d", -status);
		else           fail(FAILURE_UPDATE, "HTTP %d", status);
		return;
	}

	uint8_t digest[GOWITHME_SHA256_SIZE];
	char hex[GOWITHME_SHA256_SIZE * 2 + 1];
	gowithme_sha256(data, update.size, digest);
	for(int i = 0; i < GOWITHME_SHA256_SIZE; i++) snprintf(hex + i * 2, 3, "%02x", digest[i]);
	if(strcmp(hex, update.sha256) != 0) { free(data); fail(FAILURE_UPDATE, "sum %d", 0); return; }

	int code = update_apply(data, update.size);
	free(data);
	if(code != 0) { fail(FAILURE_UPDATE, "write %x", code); return; }

	if(flip_pending) flip_wait();
	cellPadEnd();
	net_close();
	sys_game_process_exitspawn2(OWN_DIR "/EBOOT.BIN", NULL, NULL, NULL, 0, 1001,
	                            SYS_PROCESS_PRIMARY_STACK_SIZE_64K);
	quit = 1;
}

static void begin_pairing(void)
{
	show_now(SCREEN_CONNECTING);

	if(!net_connected()) { fail(FAILURE_OFFLINE, "net %d", 0); return; }

	/* The profile open now is the owner's: the site gives it to whoever enters the code. */
	char account[CONSOLE_PROFILE_NAME_MAX], account_id[CONSOLE_PROFILE_ID_MAX];
	foreground_account(&settings, account, sizeof(account), account_id, sizeof(account_id));

	int status = pair_start(&settings, device_name, account, gowithme_console_id,
	                        gowithme_sys_firmware, gowithme_sys_cfw, &pairing);
	if(status != 200)
	{
		if(status < 0) fail(FAILURE_OFFLINE, "net %d", -status);
		else           fail(FAILURE_REFUSED, "HTTP %d", status);
		return;
	}

	state.has_key = settings.token[0] != 0;
	code_started = now_seconds();
	next_poll = code_started + (uint64_t)pairing.interval;
	state.seconds_left = CODE_LIFETIME;
	state.retrying = 0;

	/* The QR code opens the page with the code filled in. */
	code_addresses(pairing.code);
	state.screen = SCREEN_PAIRING;
}

/* The plugin works with a key: add it to autostart and start it. One that runs
  * already is left running: it takes a new key from its config within a minute. */
static void settle_linked(void)
{
	autostart_add();
	plugin_start();
	check_plugin();
	state.screen = SCREEN_LINKED;
	refresh_console();

	/* A newer release is offered once, before anything else. */
	if(state.update_version[0] && !update_offered)
	{
		update_offered = 1;
		update_from = state.screen;
		state.screen = SCREEN_UPDATE;
	}
}

/* Install, then pairing or its outcome; "Retry" does the same. A console not yet
  * linked first gets the intro about what this is, if the
  * person has not paged through it yet (welcomed). */
static void start(int welcomed)
{
	state.failure = FAILURE_NONE;
	state.failure_detail[0] = 0;
	if(legacy_stop() == 0) legacy_adopt();
	settings_read(&settings);
	check_plugin();

	if(!settings.token[0] && !welcomed)
	{
		state.screen = SCREEN_WELCOME;
		return;
	}

	show_now(SCREEN_INSTALLING);

	/* A new version is only put in place of the file: an old one that is running
	  * stays until the console restarts, and the new one starts with it. Taking a
	  * plugin out of the XMB and loading another right after it can hang the console. */
	int changed = 0;
	int code = plugin_copy(&changed);
	if(code != 0) { fail(FAILURE_INSTALL, "copy %x", code); return; }
	if(changed && state.plugin_running) state.new_version_waits = 1;

	if(settings.token[0] && !linking_again)
	{
		profile_read(state.profile_url, sizeof(state.profile_url));
		settle_linked();
	}
	else begin_pairing();
}

/* The report from help: gathered, sent with the console's key, and its code
  * or the reason it did not go on the screen. */
static void send_report(void)
{
	static char json[GOWITHME_REPORT_BODY_MAX];
	report_file_t files[REPORT_FILES_MAX];
	char account[sizeof(state.claim_name)], account_id[CONSOLE_PROFILE_ID_MAX];

	state.screen = SCREEN_REPORT;
	state.report = REPORT_SENDING;
	state.failure_detail[0] = 0;
	render();
	present();
	present();

	foreground_account(&settings, account, sizeof(account), account_id, sizeof(account_id));
	const int count = report_gather(files, REPORT_FILES_MAX);
	const size_t length = gowithme_report_body(json, sizeof(json), GOWITHME_VERSION, files, count,
	                                           state.plugin_running, account, account_id,
	                                           gowithme_sys_firmware, gowithme_sys_cfw);
	report_free(files, count);

	const int status = length ? report_send(&settings, json, state.report_code, sizeof(state.report_code)) : 0;
	if(status == 200) { state.report = REPORT_SENT; return; }

	state.report = status < 0 ? REPORT_OFFLINE : REPORT_REFUSED;
	if(status < 0)       snprintf(state.failure_detail, sizeof(state.failure_detail), "net %d", -status);
	else if(status > 0)  snprintf(state.failure_detail, sizeof(state.failure_detail), "HTTP %d", status);
	else                 snprintf(state.failure_detail, sizeof(state.failure_detail), "body");
}

static void open_settings(void)
{
	settings_read(&settings);
	state.popups = settings.popups;
	state.settings_row = SETTING_POPUPS;
	settings_from = state.screen;
	state.screen = SCREEN_SETTINGS;
}

/* One pass of the loop for the screen shown. */
static void step(int keys)
{
	uint64_t now = now_seconds();
	int dirty = 0;

	if(now >= next_check && state.screen != SCREEN_INSTALLING)
	{
		next_check = now + 3;
		int running = state.plugin_running;
		check_plugin();
		if(running != state.plugin_running) dirty = 1;
	}

	if((state.screen == SCREEN_LINKED || state.screen == SCREEN_CLAIM) && now >= next_refresh)
	{
		refresh_console();
		dirty = 1;
	}

	int helpful = state.screen == SCREEN_LINKED || state.screen == SCREEN_PAIRING ||
	              state.screen == SCREEN_FAILED || state.screen == SCREEN_CLAIM;
	if((keys & KEY_TRIANGLE) && helpful)
	{
		state.help_from = state.screen;
		state.screen = SCREEN_HELP;
		render();
		return;
	}

	switch(state.screen)
	{
		case SCREEN_WELCOME:
			if(keys & (KEY_CONFIRM | KEY_RIGHT))
			{
				if(state.welcome_page + 1 < WELCOME_PAGES) state.welcome_page++;
				else start(1);
				dirty = 1;
			}
			else if(keys & (KEY_BACK | KEY_LEFT))
			{
				if(state.welcome_page > 0) { state.welcome_page--; dirty = 1; }
				else if(keys & KEY_BACK) quit = 1;
			}
			break;

		case SCREEN_PAIRING:
		{
			int left = CODE_LIFETIME - (int)(now - code_started);
			if(left != state.seconds_left) { state.seconds_left = left; dirty = 1; }

			if(keys & KEY_BACK) { quit = 1; break; }
			if((keys & KEY_R1) && settings.token[0]) { open_settings(); dirty = 1; break; }

			if(left <= 0) { begin_pairing(); dirty = 1; break; }
			if(now < next_poll) break;

			char profile[sizeof(state.profile_url)] = "";
			poll_t result = pair_poll(&settings, pairing.secret, profile, sizeof(profile));
			next_poll = now_seconds() + (uint64_t)pairing.interval;
			dirty = 1;

			if(result == POLL_PAIRED)
			{
				int code = token_write(pairing.secret);
				if(code != 0) { fail(FAILURE_INSTALL, "config %x", code); break; }
				snprintf(settings.token, sizeof(settings.token), "%s", pairing.secret);
				snprintf(state.profile_url, sizeof(state.profile_url), "%s", profile);
				profile_write(profile);
				state.just_linked = 1;
				linking_again = 0;
				settle_linked();
			}
			else if(result == POLL_EXPIRED) begin_pairing();
			else state.retrying = result == POLL_UNREACHABLE;
			break;
		}

		case SCREEN_LINKED:
			if(keys & KEY_CONFIRM) quit = 1;
			else if(keys & KEY_R1)
			{
				open_settings();
				dirty = 1;
			}
			else if((keys & KEY_SQUARE) && state.update_version[0])
			{
				update_from = SCREEN_LINKED;
				state.screen = SCREEN_UPDATE;
				dirty = 1;
			}
			break;

		case SCREEN_CLAIM:
			if(keys & KEY_BACK) quit = 1;
			break;

		case SCREEN_UPDATE:
			if(keys & KEY_CONFIRM) { run_update(); dirty = 1; }
			else if(keys & KEY_BACK)
			{
				state.update_postponed = 1;
				state.screen = update_from;
				dirty = 1;
			}
			break;

		case SCREEN_HELP:
			if(keys & (KEY_BACK | KEY_TRIANGLE)) { state.screen = state.help_from; dirty = 1; }
			else if((keys & KEY_R1) && help_manages(&state)) { send_report(); dirty = 1; }
			break;

		case SCREEN_SETTINGS:
			if(keys & KEY_BACK) { state.screen = settings_from; dirty = 1; }
			else if((keys & KEY_UP) && state.settings_row > 0) { state.settings_row--; dirty = 1; }
			else if((keys & KEY_DOWN) && state.settings_row + 1 < SETTING_COUNT) { state.settings_row++; dirty = 1; }
			else if(keys & KEY_CONFIRM)
			{
				dirty = 1;
				if(state.settings_row == SETTING_POPUPS)
				{
					/* The plugin takes it up on its next cycle (plugin/config.h). */
					if(popups_write(!state.popups) == 0) state.popups = !state.popups;
				}
				else if(state.settings_row == SETTING_LINK_AGAIN)
				{
					/* The old key stays until a new one comes: a console whose owner
					  * leaves without entering the code is still linked. */
					linking_again = 1;
					begin_pairing();
				}
				else state.screen = SCREEN_CONFIRM_REMOVE;
			}
			break;

		case SCREEN_CONFIRM_REMOVE:
			if(keys & KEY_CONFIRM)
			{
				show_now(SCREEN_INSTALLING);
				plugin_stop();
				plugin_files_remove();
				settings.token[0] = 0;
				state.profile_url[0] = 0;
				check_plugin();
				state.screen = SCREEN_REMOVED;
				dirty = 1;
			}
			else if(keys & KEY_BACK) { state.screen = SCREEN_SETTINGS; dirty = 1; }
			break;

		case SCREEN_REMOVED:
			if(keys & KEY_CONFIRM) quit = 1;
			break;

		case SCREEN_REPORT:
			if((keys & KEY_CONFIRM) && state.report != REPORT_SENT) { send_report(); dirty = 1; }
			else if(keys & KEY_BACK) { state.screen = SCREEN_HELP; dirty = 1; }
			break;

		case SCREEN_FAILED:
			if(keys & KEY_CONFIRM) { start(1); dirty = 1; }
			else if(keys & KEY_BACK) quit = 1;
			break;

		default:
			break;
	}

	if(dirty) render();
}

/* ---------- launch ---------- */

static unsigned char *file_slurp(const char *path)
{
	CellFsStat st;
	int fd;
	uint64_t got = 0;

	if(cellFsStat(path, &st) != CELL_FS_SUCCEEDED) return NULL;
	unsigned char *data = malloc((size_t)st.st_size + 1);
	if(!data) return NULL;
	if(cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) { free(data); return NULL; }
	cellFsRead(fd, data, st.st_size, &got);
	cellFsClose(fd);
	if(got != st.st_size) { free(data); return NULL; }
	return data;
}

static void image_load(image_t *image, const char *name)
{
	char path[128];
	CellFsStat st;

	snprintf(path, sizeof(path), OWN_DIR "/%s.rgba", name);
	unsigned char *data = file_slurp(path);
	memset(image, 0, sizeof(*image));
	if(data && cellFsStat(path, &st) == CELL_FS_SUCCEEDED) image_from(image, data, (unsigned long)st.st_size, 1.5f);
}

/* PS3 system fonts, the same ones XMB is written in. LATIN2 adds Polish and
  * Turkish to LATIN's Latin and Cyrillic; Japanese, Korean and Chinese come from
  * their own font under it (screens.h, wide_font_file). */
static int fonts_load(void)
{
	unsigned char *regular = file_slurp(FONT_DIR "/SCE-PS3-RD-R-LATIN2.TTF");
	unsigned char *bold = file_slurp(FONT_DIR "/SCE-PS3-RD-B-LATIN2.TTF");

	if(!regular) regular = file_slurp(FONT_DIR "/SCE-PS3-RD-R-LATIN.TTF");
	if(!bold) bold = file_slurp(FONT_DIR "/SCE-PS3-RD-B-LATIN.TTF");
	if(!regular) return 0;
	if(!bold) bold = regular;
	if(!font_load(&assets.regular, regular, 0) || !font_load(&assets.bold, bold, 1)) return 0;

	const char *wide = wide_font_file(state.lang, 0), *wide_bold = wide_font_file(state.lang, 1);
	if(!wide) return 1;

	char path[128];
	snprintf(path, sizeof(path), FONT_DIR "/%s", wide);
	unsigned char *wide_data = file_slurp(path);
	unsigned char *wide_bold_data = wide_data;
	if(strcmp(wide, wide_bold) != 0)
	{
		snprintf(path, sizeof(path), FONT_DIR "/%s", wide_bold);
		wide_bold_data = file_slurp(path);
		if(!wide_bold_data) wide_bold_data = wide_data;
	}

	/* Without it the screens still draw, with '?' in place of what is missing. */
	if(font_load(&assets.wide_regular, wide_data, 2)) assets.regular.fallback = &assets.wide_regular;
	if(font_load(&assets.wide_bold, wide_bold_data, 3)) assets.bold.fallback = &assets.wide_bold;
	return 1;
}

static void read_console(void)
{
	int value = 0;

	if(cellSysutilGetSystemParamInt(CELL_SYSUTIL_SYSTEMPARAM_ID_LANG, &value) == CELL_OK)
		state.lang = gowithme_lang_of_sysutil(value);
	if(cellSysutilGetSystemParamInt(CELL_SYSUTIL_SYSTEMPARAM_ID_ENTER_BUTTON_ASSIGN, &value) == CELL_OK)
		state.circle_enter = value == CELL_SYSUTIL_ENTER_BUTTON_ASSIGN_CIRCLE;
	cellSysutilGetSystemParamString(CELL_SYSUTIL_SYSTEMPARAM_ID_NICKNAME, device_name, sizeof(device_name));

	gowithme_system_read();
	state.hen = strncmp(gowithme_sys_cfw, "PS3HEN", 6) == 0;
	gowithme_console_id_read();
}

int main(void)
{
	cellSysmoduleLoadModule(CELL_SYSMODULE_FS);
	cellSysmoduleLoadModule(CELL_SYSMODULE_IO);

	state.version = GOWITHME_VERSION;
	state.sent_minutes = -1;
	read_console();

	if(!video_init() || !fonts_load()) return 0;
	image_load(&assets.wordmark, "wordmark");
	image_load(&assets.telegram, "telegram");
	image_load(&assets.discord, "discord");
	image_load(&assets.github, "github");

	cellSysutilRegisterCallback(0, on_sysutil, NULL);
	cellPadInit(PAD_PORTS);
	net_open();

	start(0);
	render();

	while(!quit)
	{
		cellSysutilCheckCallback();
		step(pad_pressed());
		present();
	}

	if(flip_pending) flip_wait();
	cellPadEnd();
	net_close();
	return 0;
}
