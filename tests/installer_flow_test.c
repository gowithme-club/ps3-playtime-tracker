/* What the installer does to a console, button by button.
 *
 * installer/app/main.c is compiled as it is; the disk, the payload's plugin slots and
 * the server are played here. What matters most is when the plugin is loaded into
 * the XMB and taken out of it: a load right after an unload can hang the console,
 * so neither an update nor another link may cause one.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TITLE_ID "GOWITHME0"
#define main installer_main
#include "../installer/app/main.c"
#undef main

static int failed;

static void check(const char *what, int got, int expected)
{
	if(got == expected) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got %d, expected %d\n", what, got, expected);
	failed = 1;
}

/* ---------- the console ---------- */

#define PACKAGE "new"

static struct
{
	const char *disk;            /* the version in the plugin's file, NULL without one */
	const char *running;         /* the version in the XMB, NULL when none is */
	char key[96];                /* in the plugin's config */
	char page[192];              /* the owner's page kept by the installer */
	int autostart, files;

	int loads, unloads;

	int server;                  /* what it answers a request for a code: 200, another status or an error */
	int refused;                 /* the console was unlinked on the site: 401 to its key */
	int entered;                 /* the code has been entered on the site */
	int reports;                 /* how many reports reached the server or tried to */
	int64_t clock;
} console;

int64_t sys_time_get_system_time(void) { return console.clock * 1000000; }

void settings_read(settings_t *s)
{
	memset(s, 0, sizeof(*s));
	snprintf(s->token, sizeof(s->token), "%s", console.key);
	snprintf(s->host, sizeof(s->host), "gowithme.club");
	s->port = 80;
	s->popups = 1;
}

int plugin_copy(int *changed)
{
	*changed = !console.disk || strcmp(console.disk, PACKAGE) != 0;
	console.disk = PACKAGE;
	console.files = 1;
	return 0;
}

int token_write(const char *token) { snprintf(console.key, sizeof(console.key), "%s", token); return 0; }
int popups_write(int on) { (void)on; return 0; }
int autostart_add(void) { console.autostart = 1; return 0; }
void autostart_drop(void) { console.autostart = 0; }
void profile_read(char *out, size_t size) { snprintf(out, size, "%s", console.page); }
void profile_write(const char *url) { snprintf(console.page, sizeof(console.page), "%s", url); }
int sent_minutes(void) { return -1; }
int update_apply(const unsigned char *data, size_t size) { (void)data; (void)size; return 0; }
int report_gather(report_file_t *files, int max) { (void)files; (void)max; return 0; }
void report_free(report_file_t *files, int count) { (void)files; (void)count; }
int console_profiles(const settings_t *s, console_profile_t *out, int max) { (void)s; (void)out; (void)max; return -1; }
void legacy_adopt(void) {}

void foreground_account(const settings_t *s, char *out, size_t size, char *id, size_t id_size)
{
	(void)s;
	snprintf(out, size, "Player");
	snprintf(id, id_size, "00000001");
}

void plugin_files_remove(void)
{
	console.disk = NULL;
	console.key[0] = console.page[0] = 0;
	console.autostart = console.files = 0;
}

int loader_available(void) { return 1; }
int plugin_slot(void) { return console.running ? 1 : -1; }
int legacy_stop(void) { return 0; }

int plugin_start(void)
{
	if(console.running) return 0;
	console.running = console.disk;
	console.loads++;
	return 0;
}

int plugin_stop(void)
{
	if(console.running) console.unloads++;
	console.running = NULL;
	return 0;
}

void net_open(void) {}
void net_close(void) {}
int net_connected(void) { return console.server > 0; }

int pair_start(const settings_t *server, const char *device, const char *profile, const char *console_id,
               const char *firmware, const char *cfw, pairing_t *out)
{
	(void)server; (void)device; (void)profile; (void)console_id; (void)firmware; (void)cfw;
	snprintf(out->code, sizeof(out->code), "123456");
	snprintf(out->secret, sizeof(out->secret), "second key");
	out->interval = 3;
	return console.server;
}

poll_t pair_poll(const settings_t *server, const char *secret, char *profile_url, size_t size)
{
	(void)server; (void)secret;
	if(!console.entered) return POLL_PENDING;
	snprintf(profile_url, size, "https://gowithme.club/player/Second");
	return POLL_PAIRED;
}

int console_heartbeat(const settings_t *server, const char *account, const char *account_id,
                      const console_profile_t *profiles, int count, const char *console_id,
                      const char *firmware, const char *cfw, console_reply_t *out)
{
	(void)server; (void)account; (void)account_id; (void)profiles; (void)count; (void)console_id; (void)firmware; (void)cfw;
	memset(out, 0, sizeof(*out));
	return console.refused ? 401 : console.server;
}

int update_check(const settings_t *server, const char *from, update_t *out) { (void)server; (void)from; (void)out; return 404; }
int update_fetch(const settings_t *server, const update_t *u, unsigned char **data) { (void)server; (void)u; (void)data; return 404; }
int report_send(const settings_t *server, const char *json, char *code, size_t size)
{
	(void)server; (void)json;
	console.reports++;
	if(console.server == 200) snprintf(code, size, "K7Q2M");
	return console.server;
}

void draw_screen(canvas_t *c, const assets_t *assets, const screen_state_t *s) { (void)c; (void)assets; (void)s; }
void canvas_fit(canvas_t *c, uint32_t *pixels, int w, int h, int stride) { (void)c; (void)pixels; (void)w; (void)h; (void)stride; }
int image_from(image_t *image, const uint8_t *data, unsigned long size, float density) { (void)image; (void)data; (void)size; (void)density; return 0; }
int font_load(font_t *font, const unsigned char *data, int id) { (void)font; (void)data; (void)id; return 0; }
const char *wide_font_file(int lang, int bold) { (void)lang; (void)bold; return NULL; }
int help_manages(const screen_state_t *s) { return s->help_from == SCREEN_LINKED; }

/* ---------- the player ---------- */

/* The installer is opened: it starts with nothing in memory. */
static void open_installer(void)
{
	memset(&state, 0, sizeof(state));
	memset(&settings, 0, sizeof(settings));
	memset(&pairing, 0, sizeof(pairing));
	quit = 0;
	linking_again = 0;
	update_offered = 0;
	next_poll = next_check = next_refresh = 0;
	console.loads = console.unloads = 0;
	start(0);
}

static void press(int key) { console.clock++; step(key); }

static void wait_for(int seconds) { for(int i = 0; i < seconds; i++) press(0); }

static void linked_console(const char *disk, const char *running)
{
	memset(&console, 0, sizeof(console));
	console.server = 200;
	console.disk = disk;
	console.running = running;
	console.autostart = console.files = 1;
	snprintf(console.key, sizeof(console.key), "first key");
	snprintf(console.page, sizeof(console.page), "https://gowithme.club/player/First");
}

static void choose(int row)
{
	press(KEY_R1);
	while(state.settings_row < row) press(KEY_DOWN);
	press(KEY_CONFIRM);
}

int main(void)
{
	printf("the first install\n");
	memset(&console, 0, sizeof(console));
	console.server = 200;
	open_installer();
	check("it says what it is first", state.screen, SCREEN_WELCOME);
	check("and puts nothing on the console yet", console.files, 0);
	press(KEY_CONFIRM);
	press(KEY_CONFIRM);
	check("then shows a code", state.screen, SCREEN_PAIRING);
	check("the plugin is not running yet", console.running != NULL, 0);
	console.entered = 1;
	wait_for(4);
	check("the code is entered: linked", state.screen, SCREEN_LINKED);
	check("the key is in the config", strcmp(console.key, "second key"), 0);
	check("the plugin starts with the console", console.autostart, 1);
	check("and runs now, loaded once", console.running && console.loads == 1, 1);
	check("nothing was taken out of the XMB", console.unloads, 0);
	check("no other version waits", state.new_version_waits, 0);

	printf("a new version over an old one that is running\n");
	linked_console("old", "old");
	open_installer();
	check("the console stays linked", state.screen, SCREEN_LINKED);
	check("the new version is on the disk", strcmp(console.disk, PACKAGE), 0);
	check("the old one keeps running", strcmp(console.running, "old"), 0);
	check("nothing was loaded or taken out", console.loads + console.unloads, 0);
	check("the screen knows the new one waits", state.new_version_waits, 1);
	console.running = console.disk;
	open_installer();
	check("after a restart nothing waits", state.new_version_waits, 0);
	check("and nothing is loaded again", console.loads + console.unloads, 0);

	printf("a new version while no plugin is running\n");
	linked_console("old", NULL);
	open_installer();
	check("the new one is loaded", console.running && strcmp(console.running, PACKAGE) == 0, 1);
	check("once, with nothing taken out", console.loads * 10 + console.unloads, 10);
	check("nothing waits", state.new_version_waits, 0);

	printf("the installer opened again\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	wait_for(100);
	check("linked", state.screen, SCREEN_LINKED);
	check("the plugin is left as it is", console.loads + console.unloads, 0);

	printf("link again, and the code is entered\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	choose(SETTING_LINK_AGAIN);
	check("another code", state.screen, SCREEN_PAIRING);
	check("the old key holds meanwhile", strcmp(console.key, "first key"), 0);
	console.entered = 1;
	wait_for(4);
	check("linked", state.screen, SCREEN_LINKED);
	check("with the new key", strcmp(console.key, "second key"), 0);
	check("and the new owner's page", strcmp(state.profile_url, "https://gowithme.club/player/Second"), 0);
	check("which is kept", strcmp(console.page, state.profile_url), 0);
	check("the plugin was neither loaded nor taken out", console.loads + console.unloads, 0);

	printf("link again, and the player leaves\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	choose(SETTING_LINK_AGAIN);
	press(KEY_BACK);
	check("the installer closes", quit, 1);
	open_installer();
	check("the console is linked as before", state.screen, SCREEN_LINKED);
	check("with its own key", strcmp(console.key, "first key"), 0);
	check("and page", strcmp(state.profile_url, "https://gowithme.club/player/First"), 0);
	check("the plugin was left alone", console.loads + console.unloads, 0);

	printf("link again without a network\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	console.server = -3;
	choose(SETTING_LINK_AGAIN);
	check("it says so", state.screen == SCREEN_FAILED && state.failure == FAILURE_OFFLINE, 1);
	press(KEY_CONFIRM);
	check("trying again asks for a code again", state.screen, SCREEN_FAILED);
	console.server = 200;
	press(KEY_CONFIRM);
	check("and gets it with the network back", state.screen, SCREEN_PAIRING);
	wait_for(CODE_LIFETIME + 2);
	check("a code that ran out is followed by another", state.screen, SCREEN_PAIRING);
	console.entered = 1;
	wait_for(4);
	check("linked with the new key", state.screen == SCREEN_LINKED && !strcmp(console.key, "second key"), 1);
	check("the plugin was left alone", console.loads + console.unloads, 0);

	printf("a report that does not go at once\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	console.server = -3;
	press(KEY_TRIANGLE);
	press(KEY_R1);
	check("it says the server is out of reach", state.screen == SCREEN_REPORT && state.report == REPORT_OFFLINE, 1);
	console.server = 200;
	press(KEY_CONFIRM);
	check("trying again sends it", state.report == REPORT_SENT && !strcmp(state.report_code, "K7Q2M"), 1);
	press(KEY_CONFIRM);
	check("a report that went is not sent again", console.reports, 2);
	press(KEY_BACK);
	check("back to Help", state.screen, SCREEN_HELP);

	printf("the console was unlinked on the site\n");
	linked_console(PACKAGE, PACKAGE);
	console.refused = 1;
	open_installer();
	check("a code at once", state.screen, SCREEN_PAIRING);
	press(KEY_R1);
	check("Settings are within reach", state.screen, SCREEN_SETTINGS);
	press(KEY_BACK);
	check("and go back to the code", state.screen, SCREEN_PAIRING);
	press(KEY_BACK);
	open_installer();
	check("a player who left finds a code again", state.screen, SCREEN_PAIRING);
	console.entered = 1;
	console.refused = 0;
	wait_for(4);
	check("linked with the new key", state.screen == SCREEN_LINKED && !strcmp(console.key, "second key"), 1);
	check("the plugin was left alone", console.loads + console.unloads, 0);

	printf("unlinked while the installer is open, then removed\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	console.refused = 1;
	wait_for(LINKED_POLL_SECONDS + 2);
	check("a code", state.screen, SCREEN_PAIRING);
	choose(SETTING_REMOVE);
	press(KEY_CONFIRM);
	check("removed", state.screen == SCREEN_REMOVED && !console.files && !console.key[0], 1);

	printf("remove the tracker\n");
	linked_console(PACKAGE, PACKAGE);
	open_installer();
	choose(SETTING_REMOVE);
	check("it asks first", state.screen, SCREEN_CONFIRM_REMOVE);
	press(KEY_CONFIRM);
	check("removed", state.screen, SCREEN_REMOVED);
	check("the plugin is out of the XMB", console.running != NULL, 0);
	check("nothing is loaded after it", console.unloads * 10 + console.loads, 10);
	check("no files, no key, no autostart", console.files || console.key[0] || console.autostart, 0);

	printf("installer: %s\n", failed ? "FAILED" : "OK");
	return failed;
}
