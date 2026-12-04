/* Notification language: Russian on a console with the Russian system language, English
 * on all others, like the PS5 and Switch clients.
 *
 * The choice of string is separate from reading the setting and is covered by a host test
 * (tests/msg_test.c); the reading itself is not built under GOWITHME_HOST_TEST.
 */

#ifndef GOWITHME_LANG_H
#define GOWITHME_LANG_H

#include <stdint.h>

#define GOWITHME_LANG_EN 0
#define GOWITHME_LANG_RU 1

/* Russian in the system language setting (xRegistry, /setting/system/language):
 * 0 is German, 1 is English, ... 7 is Russian. The same series is in webMAN MOD
 * (include/init/language.h). */
#define GOWITHME_SYSTEM_LANG_RU 7

static int gowithme_lang = GOWITHME_LANG_EN;

#define GOWITHME_TR(en, ru) (gowithme_lang == GOWITHME_LANG_RU ? (ru) : (en))

static int gowithme_lang_of(int system_code)
{
	return system_code == GOWITHME_SYSTEM_LANG_RU ? GOWITHME_LANG_RU : GOWITHME_LANG_EN;
}

#ifndef GOWITHME_HOST_TEST

/* Index of GetSystemLanguage in the xsettings method table (xsetting_0AF1F161);
 * the layout is from vsh/xregistry.h of webMAN MOD, as with xusers in account.h. */
#define GOWITHME_XSETTINGS_GET_LANGUAGE 10

/* Reads the system language, once at load. If something is not found, English
 * stays. */
static void gowithme_lang_read(void)
{
	void **(*xsettings)(void) = getNIDfunc("xsetting", 0x0AF1F161);
	if(!xsettings) return;

	void **iface = xsettings();
	if(!iface) return;

	int32_t (*GetSystemLanguage)(int32_t *) =
		(int32_t (*)(int32_t *))iface[GOWITHME_XSETTINGS_GET_LANGUAGE];
	if(!GetSystemLanguage) return;

	int32_t code = -1;
	GetSystemLanguage(&code);

	gowithme_lang = gowithme_lang_of((int)code);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_LANG_H */
