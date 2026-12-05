/* Host test of the languages: both maps from a system language code, and every
 * translation of the plugin's notifications (messages.h) and the installer's
 * screens (installer/app/texts.h).
 *
 * A translation is code: printf and the plugin's own formatter fill its %s and
 * %d in order, the toast counts its line breaks, the installer fills it into a
 * fixed buffer. A wrong one is found here, not at the TV.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "lang.h"
#include "messages.h"
#include "texts.h"
#include "screens.h"

static int failures = 0;

static void fail(const char *what, const char *lang, const char *key)
{
	printf("  FAIL %s: %s, %s\n", what, lang, key);
	failures++;
}

static void check_map(const char *what, int got, int want)
{
	if(got == want) return;
	printf("  FAIL %s: got %s, expected %s\n", what, gowithme_lang_tags[got], gowithme_lang_tags[want]);
	failures++;
}

/* The conversions in order, as one string: "%s %d %02d". "%%" is a percent sign. */
static void conversions(const char *s, char *out, size_t size)
{
	size_t at = 0;

	out[0] = 0;
	for(; *s; s++)
	{
		if(*s != '%') continue;

		const char *start = s++;
		while(*s && strchr("0123456789.-+ #l", *s)) s++;
		if(!*s) break;

		size_t len = (size_t)(s - start) + 1;
		if(at + len + 2 >= size) break;
		memcpy(out + at, start, len);
		at += len;
		out[at++] = ' ';
		out[at] = 0;
	}
}

static int count(const char *s, char c)
{
	int n = 0;
	for(; *s; s++) n += *s == c;
	return n;
}

static int has_zwsp(const char *s)
{
	return strstr(s, "\xE2\x80\x8B") != NULL;
}

static int utf8_whole(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;

	while(*p)
	{
		int need = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 :
		           (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
		if(need < 0) return 0;
		p++;
		for(int i = 0; i < need; i++, p++) if((*p & 0xC0) != 0x80) return 0;
	}

	return 1;
}

/* One table: every line present, whole UTF-8, English's conversions and line breaks. */
static void check_table(const char *name, const char *const *table, int rows, const char *const *keys,
                        int zwsp_allowed)
{
	int before = failures;

	for(int id = 0; id < rows; id++)
	{
		const char *en = table[id * GOWITHME_LANG_COUNT + GOWITHME_LANG_EN];
		char want[64], got[64];

		conversions(en, want, sizeof(want));

		for(int lang = 0; lang < GOWITHME_LANG_COUNT; lang++)
		{
			const char *tag = gowithme_lang_tags[lang];
			const char *s = table[id * GOWITHME_LANG_COUNT + lang];

			if(!s) { fail("no translation", tag, keys[id]); continue; }
			if(!utf8_whole(s)) fail("broken UTF-8", tag, keys[id]);

			conversions(s, got, sizeof(got));
			if(strcmp(got, want) != 0)
			{
				printf("  FAIL conversions differ: %s, %s: \"%s\", English \"%s\"\n", tag, keys[id], got, want);
				failures++;
			}

			if(count(s, '\n') != count(en, '\n')) fail("line breaks differ from English", tag, keys[id]);

			int cjk = lang == GOWITHME_LANG_JA || lang == GOWITHME_LANG_ZH_HANS || lang == GOWITHME_LANG_ZH_HANT;
			if(has_zwsp(s) && !(zwsp_allowed && cjk)) fail("U+200B where nothing breaks on it", tag, keys[id]);

			/* canvas.c's draw_paragraph lays a line out in 512 bytes. */
			if(strlen(s) >= 512) fail("longer than a paragraph's buffer", tag, keys[id]);
		}
	}

	if(failures == before)
		printf("  ok   %s: %d strings in %d languages, conversions and line breaks as in English\n",
		       name, rows, GOWITHME_LANG_COUNT);
}

/* The longest a screen fills into its buffer: snprintf must not cut it. */
static void check_filled(void)
{
	screen_state_t s;
	char address[sizeof(s.pair_address)], detail[sizeof(s.failure_detail)];
	char text[SCREEN_TEXT_MAX * 2];
	int before = failures;

	memset(address, 'W', sizeof(address) - 1);
	address[sizeof(address) - 1] = 0;
	memset(detail, '9', sizeof(detail) - 1);
	detail[sizeof(detail) - 1] = 0;

	for(int lang = 0; lang < GOWITHME_LANG_COUNT; lang++)
	{
		const char *tag = gowithme_lang_tags[lang];
		const char *scan = installer_strings[S_SCAN][lang];
		const char *changes = installer_strings[S_CODE_CHANGES][lang];
		const char *retrying = installer_strings[S_RETRYING][lang];
		const char *support = installer_strings[S_SUPPORT_CODE][lang];

		if(!scan || !changes || !retrying || !support) continue; /* reported above */

		if(snprintf(text, sizeof(text), scan, address) >= SCREEN_TEXT_MAX)
			fail("the pairing line with the longest address does not fit", tag, "scan");
		if(snprintf(text, sizeof(text), changes, 99, 59) >= SCREEN_TEXT_MAX)
			fail("the countdown does not fit", tag, "code_changes");
		if(snprintf(text, sizeof(text), "%s", retrying) >= SCREEN_TEXT_MAX)
			fail("does not fit", tag, "retrying");
		if(snprintf(text, sizeof(text), support, detail) >= SCREEN_SHORT_TEXT_MAX)
			fail("the longest support code does not fit", tag, "support_code");
	}

	if(failures == before) printf("  ok   the longest filled-in strings fit the screens' buffers\n");
}

int main(void)
{
	printf("language codes:\n");
	{
		int before = failures;

		check_map("cellSysutil 0", gowithme_lang_of_sysutil(0), GOWITHME_LANG_JA);
		check_map("cellSysutil 1", gowithme_lang_of_sysutil(1), GOWITHME_LANG_EN);
		check_map("cellSysutil 8", gowithme_lang_of_sysutil(8), GOWITHME_LANG_RU);
		check_map("cellSysutil 10", gowithme_lang_of_sysutil(10), GOWITHME_LANG_ZH_HANT);
		check_map("cellSysutil 17", gowithme_lang_of_sysutil(17), GOWITHME_LANG_PT_BR);
		check_map("cellSysutil 18", gowithme_lang_of_sysutil(18), GOWITHME_LANG_EN);
		check_map("cellSysutil 19", gowithme_lang_of_sysutil(19), GOWITHME_LANG_TR);
		check_map("cellSysutil 20", gowithme_lang_of_sysutil(20), GOWITHME_LANG_EN);
		check_map("cellSysutil -1", gowithme_lang_of_sysutil(-1), GOWITHME_LANG_EN);

		check_map("xRegistry 0", gowithme_lang_of_xregistry(0), GOWITHME_LANG_DE);
		check_map("xRegistry 1", gowithme_lang_of_xregistry(1), GOWITHME_LANG_EN);
		check_map("xRegistry 2", gowithme_lang_of_xregistry(2), GOWITHME_LANG_ES);
		check_map("xRegistry 3", gowithme_lang_of_xregistry(3), GOWITHME_LANG_FR);
		check_map("xRegistry 7", gowithme_lang_of_xregistry(7), GOWITHME_LANG_RU);
		check_map("xRegistry 8", gowithme_lang_of_xregistry(8), GOWITHME_LANG_JA);
		check_map("xRegistry 9", gowithme_lang_of_xregistry(9), GOWITHME_LANG_KO);
		check_map("xRegistry 18", gowithme_lang_of_xregistry(18), GOWITHME_LANG_EN);
		check_map("xRegistry 19", gowithme_lang_of_xregistry(19), GOWITHME_LANG_TR);
		check_map("xRegistry 20", gowithme_lang_of_xregistry(20), GOWITHME_LANG_EN);
		check_map("xRegistry -1", gowithme_lang_of_xregistry(-1), GOWITHME_LANG_EN);

		/* Every language is reachable from both numberings: a translation nobody can
		 * see is a mistake in a map. */
		for(int lang = 0; lang < GOWITHME_LANG_COUNT; lang++)
		{
			int sysutil = 0, xregistry = 0;
			for(int code = 0; code < 32; code++)
			{
				sysutil |= gowithme_lang_of_sysutil(code) == lang;
				xregistry |= gowithme_lang_of_xregistry(code) == lang;
			}
			if(!sysutil) fail("no cellSysutil code leads to", gowithme_lang_tags[lang], "");
			if(!xregistry) fail("no xRegistry code leads to", gowithme_lang_tags[lang], "");
		}

		if(failures == before) printf("  ok   both numberings, every language reachable, unknown codes are English\n");
	}

	printf("translations:\n");
	{
		static const char *const plugin_keys[GOWITHME_S_COUNT] = {
#define KEY(id) [GOWITHME_S_##id] = #id
			KEY(STARTED), KEY(NO_TOKEN), KEY(TOKEN_FOUND), KEY(OFFLINE), KEY(LEGACY), KEY(AUTOSTART),
			KEY(TROPHIES_SENT), KEY(TROPHIES_NOT_SENT), KEY(RECORDED), KEY(TOTAL), KEY(NOT_SENT),
			KEY(REFUSED), KEY(NOT_RECORDED), KEY(SEND_LATER), KEY(SPAN_LT1), KEY(SPAN_MIN), KEY(SPAN_H),
			KEY(SPAN_HMIN), KEY(ERR_SOCKET), KEY(ERR_RESOLVE), KEY(ERR_CONNECT), KEY(ERR_SEND),
			KEY(ERR_RECV), KEY(ERR_PARSE), KEY(HTTP_400), KEY(HTTP_401), KEY(HTTP_403), KEY(HTTP_404),
			KEY(HTTP_413), KEY(HTTP_429), KEY(HTTP_5XX), KEY(CODE),
#undef KEY
		};
		static const char *installer_keys[S_COUNT];

		for(int id = 0; id < S_COUNT; id++) installer_keys[id] = installer_strings[id][GOWITHME_LANG_EN];
		for(int id = 0; id < GOWITHME_S_COUNT; id++)
			if(!plugin_keys[id]) { printf("  FAIL a notification without a name in this test: %d\n", id); failures++; }

		check_table("notifications", &gowithme_strings[0][0], GOWITHME_S_COUNT, plugin_keys, 0);
		check_table("installer", &installer_strings[0][0], S_COUNT, installer_keys, 1);
		check_filled();
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
