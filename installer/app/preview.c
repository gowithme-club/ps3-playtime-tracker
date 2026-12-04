/* The installer screens drawn on a computer, in both languages: PPM snapshots
  * to check the layout by eye, without a console or an emulator.
 *
  *   make preview FONTS=<firmware fonts directory>
 *
  * The fonts are the PS3 system fonts (dev_flash/data/font), the same ones the
  * installer reads on the console.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "screens.h"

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
	if(argc < 4) { fprintf(stderr, "preview <fonts> <assets> <out> [width height]\n"); return 2; }

	const char *fonts = argv[1], *assets_dir = argv[2], *out = argv[3];
	const int width = argc > 5 ? atoi(argv[4]) : 1920, height = argc > 5 ? atoi(argv[5]) : 1080;
	char path[512];
	unsigned long size;
	assets_t assets;

	snprintf(path, sizeof(path), "%s/SCE-PS3-RD-R-LATIN.TTF", fonts);
	font_load(&assets.regular, slurp(path, &size), 0);
	snprintf(path, sizeof(path), "%s/SCE-PS3-RD-B-LATIN.TTF", fonts);
	font_load(&assets.bold, slurp(path, &size), 1);
	image(&assets.wordmark, assets_dir, "wordmark");
	image(&assets.telegram, assets_dir, "telegram");
	image(&assets.discord, assets_dir, "discord");
	image(&assets.github, assets_dir, "github");

	canvas_t canvas;
	canvas_fit(&canvas, calloc((size_t)width * height, 4), width, height, width);

	static const struct { screen_id_t screen; const char *name; int page, running, nick; screen_id_t from; failure_t failure; } shots[] = {
		{ SCREEN_WELCOME, "1-welcome", 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_WELCOME, "2-steps", 1, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_CONNECTING, "3-connecting", 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_PAIRING, "4-pairing", 0, 0, 0, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "5-linked", 0, 1, 1, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_LINKED, "6-linked-reboot", 0, 0, 1, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_HELP, "7-help", 0, 1, 1, SCREEN_LINKED, FAILURE_NONE },
		{ SCREEN_FAILED, "8-offline", 0, 0, 0, SCREEN_LINKED, FAILURE_OFFLINE },
		{ SCREEN_CONFIRM_REMOVE, "9-remove", 0, 1, 1, SCREEN_LINKED, FAILURE_NONE },
	};

	for(int lang = 0; lang < 2; lang++)
		for(size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); i++)
		{
			screen_state_t s;
			memset(&s, 0, sizeof(s));
			s.ru = lang == 0;
			s.hen = 1;
			s.version = "1.1.0";
			s.screen = shots[i].screen;
			s.welcome_page = shots[i].page;
			s.plugin_running = shots[i].running;
			s.help_from = shots[i].from;
			s.failure = shots[i].failure;
			strcpy(s.code, "482915");
			strcpy(s.pair_url, "https://gowithme.club/ps3?code=482915");
			strcpy(s.pair_address, "gowithme.club/ps3");
			s.seconds_left = 9 * 60 + 41;
			if(shots[i].nick) strcpy(s.profile_url, "https://gowithme.club/player/skyrunner");
			if(s.failure == FAILURE_OFFLINE) strcpy(s.failure_detail, "-3");

			draw_screen(&canvas, &assets, &s);
			snprintf(path, sizeof(path), "%s-%s", shots[i].name, lang == 0 ? "ru" : "en");
			save(&canvas, out, path);
		}
	return 0;
}
