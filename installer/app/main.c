/* gowithme.club для PS3: программа из пакета, которую ставят на консоль с
 * HEN или CFW и открывают из XMB.
 *
 * Кладёт на место плагин, который везёт с собой, запускает его без
 * перезагрузки и привязывает консоль кодом с QR-кодом, как установщик для
 * Switch (switch-playtime-tracker/installer/source/main.cpp). Ключ, который
 * выдаёт сервер, она пишет в конфиг плагина, строку загрузки — в
 * autoexec.bat webMAN. Открытая снова, обновляет плагин и показывает, к кому
 * привязана консоль.
 *
 * PSID читается только для анонимного идентификатора консоли и уходит на
 * сервер хешем (plugin/console_id.h): ни он, ни идентификатор на экран не
 * попадают.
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
#include "system.h"
#include "version.h"

#include "files.h"
#include "loader.h"
#include "net.h"
#include "screens.h"

SYS_PROCESS_PARAM(1001, 0x40000)

#define OWN_DIR   "/dev_hdd0/game/" TITLE_ID "/USRDIR"
#define FONT_DIR  "/dev_flash/data/font"

/* Сколько живёт код на сервере (PAIRING_TTL_MS в src/device-pairing.js);
 * когда кончается, просим новый. */
#define CODE_LIFETIME 600

#define CB_SIZE   0x10000
#define HOST_SIZE (1024 * 1024)
#define PAD_PORTS CELL_PAD_MAX_PORT_NUM

/* ---------- экран ---------- */

static uint32_t width, height;
static uint32_t *buffer[2];       /* в памяти графического процессора */
static uint32_t *frame;           /* рисуем здесь: читать видеопамять процессору долго */
static int back;
static int stale[2] = { 1, 1 };
static int flip_pending;
static volatile int quit;

static assets_t assets;
static screen_state_t state;

static void on_sysutil(uint64_t status, uint64_t param, void *userdata)
{
	(void)param; (void)userdata;
	if(status == CELL_SYSUTIL_REQUEST_EXITGAME) quit = 1;
}

/* Как в примере gcm/basic из SDK: libgcm, видеовыход в текущем
 * разрешении, два буфера в локальной памяти. */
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
	stale[0] = stale[1] = 1;
}

/* Переключение кадра ждём с пределом: застрявшее не должно лишить программу
 * выхода. */
static void flip_wait(void)
{
	for(int i = 0; i < 3300 && cellGcmGetFlipStatus() != 0; i++) sys_timer_usleep(300);
}

static void present(void)
{
	if(flip_pending) flip_wait();
	cellGcmResetFlipStatus();
	flip_pending = 0;

	if(stale[back])
	{
		memcpy(buffer[back], frame, width * height * 4);
		stale[back] = 0;
	}

	if(cellGcmSetFlip(gCellGcmCurrentContext, (uint8_t)back) != CELL_OK) { sys_timer_usleep(16000); return; }
	cellGcmFlush(gCellGcmCurrentContext);
	cellGcmSetWaitFlip(gCellGcmCurrentContext);
	flip_pending = 1;
	back ^= 1;
}

/* Экран, который покажется до долгого шага: запрос к серверу или копирование
 * держат программу, и без этого на экране остался бы прошлый. */
static void show_now(screen_id_t screen)
{
	state.screen = screen;
	render();
	present();
	present();
}

/* ---------- кнопки ---------- */

enum { KEY_CONFIRM = 1, KEY_BACK = 2, KEY_TRIANGLE = 4, KEY_SQUARE = 8, KEY_LEFT = 16, KEY_RIGHT = 32 };

static uint32_t held[PAD_PORTS];

/* Нажатые с прошлого раза: геймпад отвечает пустыми данными, пока ничего не
 * поменялось, поэтому помним, что было зажато. */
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
		if(down & CELL_PAD_CTRL_LEFT << 8)   keys |= KEY_LEFT;
		if(down & CELL_PAD_CTRL_RIGHT << 8)  keys |= KEY_RIGHT;
	}
	return keys;
}

/* ---------- установка и привязка ---------- */

static settings_t settings;
static pairing_t pairing;
static char device_name[CELL_SYSUTIL_SYSTEMPARAM_NICKNAME_SIZE];
static uint64_t code_started, next_poll, next_check;

static uint64_t now_seconds(void)
{
	return sys_time_get_system_time() / 1000000;
}

/* detail — код для поддержки: что именно не вышло. */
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

static void begin_pairing(void)
{
	show_now(SCREEN_CONNECTING);

	if(!net_connected()) { fail(FAILURE_OFFLINE, "net %d", 0); return; }

	int status = pair_start(&settings, device_name, gowithme_console_id,
	                        gowithme_sys_firmware, gowithme_sys_cfw, &pairing);
	if(status != 200)
	{
		if(status < 0) fail(FAILURE_OFFLINE, "net %d", -status);
		else           fail(FAILURE_REFUSED, "HTTP %d", status);
		return;
	}

	code_started = now_seconds();
	next_poll = code_started + (uint64_t)pairing.interval;
	snprintf(state.code, sizeof(state.code), "%s", pairing.code);
	state.seconds_left = CODE_LIFETIME;
	state.retrying = 0;

	/* QR-код открывает страницу сайта с подставленным кодом; домашний сервер
	 * (host и port в конфиге) — свою. */
	if(home_server())
	{
		char address[128];
		if(settings.port == 80) snprintf(address, sizeof(address), "%s", settings.host);
		else                    snprintf(address, sizeof(address), "%s:%u", settings.host, settings.port);
		snprintf(state.pair_url, sizeof(state.pair_url), "http://%s/ps3?code=%s", address, pairing.code);
		snprintf(state.pair_address, sizeof(state.pair_address), "%s/ps3", address);
	}
	else
	{
		snprintf(state.pair_url, sizeof(state.pair_url), "https://gowithme.club/ps3?code=%s", pairing.code);
		snprintf(state.pair_address, sizeof(state.pair_address), "gowithme.club/ps3");
	}
	state.screen = SCREEN_PAIRING;
}

/* Плагин работает с ключом: прописать в автозагрузку и запустить. */
static void settle_linked(void)
{
	autostart_add();
	plugin_start();
	check_plugin();
	state.screen = SCREEN_LINKED;
}

/* Установка, затем привязка или её итог; это же делает «Повторить». Ещё не
 * привязанную консоль сначала встречает рассказ о том, что это, если
 * человек его ещё не пролистал (welcomed). */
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

	/* Новый плагин вместо работающего старого: старый останавливается до
	 * замены файла и запускается уже новым. */
	int changed = 0, was_running = state.plugin_running;
	int code = plugin_copy(&changed);
	if(code == 0 && changed && was_running)
	{
		plugin_stop();
		code = plugin_copy(&changed);
	}
	if(code != 0) { fail(FAILURE_INSTALL, "copy %x", code); return; }

	if(settings.token[0])
	{
		profile_read(state.profile_url, sizeof(state.profile_url));
		settle_linked();
	}
	else begin_pairing();
}

/* Один проход цикла для показанного экрана. */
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

	int helpful = state.screen == SCREEN_LINKED || state.screen == SCREEN_PAIRING || state.screen == SCREEN_FAILED;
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
				settle_linked();
			}
			else if(result == POLL_EXPIRED) begin_pairing();
			else state.retrying = result == POLL_UNREACHABLE;
			break;
		}

		case SCREEN_LINKED:
			if(keys & KEY_CONFIRM) quit = 1;
			break;

		case SCREEN_HELP:
			if(help_manages(&state))
			{
				if(keys & KEY_BACK) { state.screen = state.help_from; dirty = 1; }
				else if(keys & KEY_SQUARE)
				{
					/* Старый ключ плагин держит в памяти и без файла, поэтому
					 * до нового кода он останавливается. */
					plugin_stop();
					token_write("");
					profile_write("");
					settings.token[0] = 0;
					state.profile_url[0] = 0;
					check_plugin();
					begin_pairing();
					dirty = 1;
				}
				else if(keys & KEY_TRIANGLE) { state.screen = SCREEN_CONFIRM_REMOVE; dirty = 1; }
			}
			else if(keys & (KEY_BACK | KEY_TRIANGLE)) { state.screen = state.help_from; dirty = 1; }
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
			else if(keys & KEY_BACK) { state.screen = SCREEN_HELP; dirty = 1; }
			break;

		case SCREEN_REMOVED:
			if(keys & KEY_CONFIRM) quit = 1;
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

/* ---------- запуск ---------- */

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

/* Системные шрифты PS3 — те же, которыми написан XMB; кириллица в них есть. */
static int fonts_load(void)
{
	unsigned char *regular = file_slurp(FONT_DIR "/SCE-PS3-RD-R-LATIN.TTF");
	unsigned char *bold = file_slurp(FONT_DIR "/SCE-PS3-RD-B-LATIN.TTF");

	if(!regular) return 0;
	if(!bold) bold = regular;
	return font_load(&assets.regular, regular, 0) && font_load(&assets.bold, bold, 1);
}

static void read_console(void)
{
	int value = 0;

	if(cellSysutilGetSystemParamInt(CELL_SYSUTIL_SYSTEMPARAM_ID_LANG, &value) == CELL_OK)
		state.ru = value == CELL_SYSUTIL_LANG_RUSSIAN;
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
