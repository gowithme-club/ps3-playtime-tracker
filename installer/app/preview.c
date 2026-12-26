/* The installer screens drawn on a computer: PPM snapshots to check the layout
  * by eye, without a console or an emulator. Russian and English unless other
  * languages are named:
 *
  *   make preview FONTS=<firmware fonts directory> [LANGS="ja zh-Hans"]
 *
  * The fonts are the PS3 system fonts (dev_flash/data/font), the same ones the
  * installer reads on the console.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "screens.h"
#include "version.h"

static unsigned char *slurp(const char *path, unsigned long *size)
{
	FILE *f = fopen(path, "rb");
	if(!f) { fprintf(stderr, "no file %s\n", path); exit(1); }
	fseek(f, 0, SEEK_END);
	long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	unsigned char *data = malloc((size_t)n);
	if(fread(data, 1, (size_t)n, f) != (size_t)n) exit(1);
	fclose(f);
	*size = (unsigned long)n;
	return data;
}

static unsigned char *font_file(const char *dir, const char *name)
{
	char path[512];
	unsigned long size;
	snprintf(path, sizeof(path), "%s/%s", dir, name);
	return slurp(path, &size);
}

static void image(image_t *out, const char *dir, const char *name)
{
	char path[512];
	unsigned long size;
	snprintf(path, sizeof(path), "%s/%s.rgba", dir, name);
	unsigned char *data = slurp(path, &size);
	image_from(out, data, size, 1.5f);
}

static void save(const canvas_t *c, const char *dir, const char *name)
{
	char path[512];
	snprintf(path, sizeof(path), "%s/%s.ppm", dir, name);
	FILE *f = fopen(path, "wb");
	fprintf(f, "P6\n%d %d\n255\n", c->width, c->height);
	for(int i = 0; i < c->width * c->height; i++)
	{
		uint32_t p = c->pixels[i];
		unsigned char rgb[3] = { (unsigned char)(p >> 16), (unsigned char)(p >> 8), (unsigned char)p };
		fwrite(rgb, 1, 3, f);
	}
	fclose(f);
}

int main(int argc, char **argv)
{
	if(argc < 4) { fprintf(stderr, "preview <fonts> <assets> <out> [width height [language...]]\n"); return 2; }

	const char *fonts = argv[1], *assets_dir = argv[2], *out = argv[3];
	const int width = argc > 5 ? atoi(argv[4]) : 1920, height = argc > 5 ? atoi(argv[5]) : 1080;
	char path[512];
	unsigned long size;
	assets_t assets;

	(void)size;
	font_load(&assets.regular, font_file(fonts, "SCE-PS3-RD-R-LATIN2.TTF"), 0);
	font_load(&assets.bold, font_file(fonts, "SCE-PS3-RD-B-LATIN2.TTF"), 1);
	image(&assets.wordmark, assets_dir, "wordmark");
	image(&assets.telegram, assets_dir, "telegram");
	image(&assets.discord, assets_dir, "discord");
	image(&assets.github, assets_dir, "github");

	canvas_t canvas;
	canvas_fit(&canvas, calloc((size_t)width * height, 4), width, height, width);

	/* The screens of the console UI standard first, then the rest. linked shows an
	  * update the person put off; the data is a sample. */
	static const struct
	{
		screen_id_t screen;
		const char *name;
		int page, running, nick, stats, update, postponed;
		screen_id_t from;
		failure_t failure;
	} shots[] = {
		{ SCREEN_WELCOME, "welcome", 0, 0, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_WELCOME, "steps", 1, 0, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_PAIRING, "pairing", 0, 0, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_PAIRING, "unlinked", 0, 1, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "updated", 0, 1, 1, 1, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "linked", 0, 1, 1, 1, 1, 1, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "down", 0, 0, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_UPDATE, "update", 0, 1, 1, 0, 1, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_HELP, "help", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_CONNECTING, "connecting", 0, 0, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "linked-plain", 0, 1, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "just-linked", 0, 1, 1, 1, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_FAILED, "offline", 0, 0, 0, 0, 0, 0, SCREEN_LINKED, FAILURE_OFFLINE },
		{ SCREEN_CLAIM, "claim", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_CONFIRM_REMOVE, "remove", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_REPORT, "report-sent", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_REPORT, "report-failed", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_SETTINGS, "settings", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_SETTINGS, "settings-off", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_SETTINGS, "settings-remove", 0, 1, 1, 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
	};

	static const char *const default_langs[] = { "ru", "en" };
	const char *const *langs = argc > 6 ? (const char *const *)argv + 6 : default_langs;
	const int lang_count = argc > 6 ? argc - 6 : 2;

	for(int l = 0; l < lang_count; l++)
	{
		int lang = -1;
		for(int t = 0; t < GOWITHME_LANG_COUNT; t++) if(strcmp(langs[l], gowithme_lang_tags[t]) == 0) lang = t;
		if(lang < 0) { fprintf(stderr, "no language %s\n", langs[l]); return 2; }

		/* The same fallback the installer sets up on a console in that language (main.c). */
		const char *wide = wide_font_file(lang, 0), *wide_bold = wide_font_file(lang, 1);
		assets.regular.fallback = assets.bold.fallback = NULL;
		if(wide)
		{
			/* New ones for every language: the glyph cache knows a font by its address. */
			font_t *regular = calloc(1, sizeof(font_t)), *bold = calloc(1, sizeof(font_t));
			font_load(regular, font_file(fonts, wide), 2 + lang * 2);
			font_load(bold, font_file(fonts, wide_bold), 3 + lang * 2);
			assets.regular.fallback = regular;
			assets.bold.fallback = bold;
		}

		for(size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++)
		{
			screen_state_t s;
			memset(&s, 0, sizeof(s));
			s.lang = lang;
			s.hen = 1;
			s.version = GOWITHME_VERSION;
			s.screen = shots[i].screen;
			s.welcome_page = shots[i].page;
			s.plugin_running = shots[i].running;
			s.help_from = shots[i].from;
			s.failure = shots[i].failure;
			strcpy(s.code, "482915");
			strcpy(s.pair_url, "https://gowithme.club/ps3?code=482915");
			strcpy(s.pair_address, "gowithme.club/ps3");
			s.seconds_left = 9 * 60 + 41;
			s.sent_minutes = -1;
			strcpy(s.claim_name, "ashee-radoo");
			if(shots[i].nick) strcpy(s.profile_url, "https://gowithme.club/skyrunner");
			if(s.failure == FAILURE_OFFLINE) strcpy(s.failure_detail, "-3");
			s.has_key = strcmp(shots[i].name, "unlinked") == 0;
			s.new_version_waits = strcmp(shots[i].name, "updated") == 0;
			s.just_linked = strcmp(shots[i].name, "just-linked") == 0;
			strcpy(s.report_code, "K7MRX");
			s.report = strcmp(shots[i].name, "report-failed") == 0 ? REPORT_OFFLINE : REPORT_SENT;
			if(s.report == REPORT_OFFLINE) strcpy(s.failure_detail, "net 3");
			if(shots[i].stats)
			{
				s.stats_known = 1;
				s.hours = 73;
				s.games = 42;
				s.trophies = 318;
				s.sent_minutes = 0;
			}
			if(shots[i].update)
			{
				strcpy(s.update_version, "1.3.0");
				s.update_postponed = shots[i].postponed;
				s.update_notes[0] = "The installer updates itself: when a new version is out, it shows what changed "
				                    "and installs it with one press.";
				s.update_notes[1] = "Help lists where to write to us, with QR codes for Telegram, Discord and GitHub.";
				s.update_note_count = 2;
			}

			s.popups = strcmp(shots[i].name, "settings-off") != 0;
			s.settings_row = strcmp(shots[i].name, "settings-remove") == 0 ? 2 : 0;

			draw_screen(&canvas, &assets, &s);
			snprintf(path, sizeof(path), "%s-%s", shots[i].name, langs[l]);
			save(&canvas, out, path);
		}
	}
	return 0;
}
