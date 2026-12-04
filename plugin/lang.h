/* Язык уведомлений: русский на консоли с русским языком системы, английский
 * на всех остальных — как у PS5- и Switch-клиентов.
 *
 * Выбор строки отделён от чтения настройки и проверяется хостовым тестом
 * (tests/msg_test.c); само чтение под GOWITHME_HOST_TEST не собирается.
 */

#ifndef GOWITHME_LANG_H
#define GOWITHME_LANG_H

#include <stdint.h>

#define GOWITHME_LANG_EN 0
#define GOWITHME_LANG_RU 1

/* Русский в настройке языка системы (xRegistry, /setting/system/language):
 * 0 — немецкий, 1 — английский, … 7 — русский. Тот же ряд у webMAN MOD
 * (include/init/language.h). */
#define GOWITHME_SYSTEM_LANG_RU 7

static int gowithme_lang = GOWITHME_LANG_EN;

#define GOWITHME_TR(en, ru) (gowithme_lang == GOWITHME_LANG_RU ? (ru) : (en))

static int gowithme_lang_of(int system_code)
{
	return system_code == GOWITHME_SYSTEM_LANG_RU ? GOWITHME_LANG_RU : GOWITHME_LANG_EN;
}

#ifndef GOWITHME_HOST_TEST

/* Индекс GetSystemLanguage в таблице методов xsettings (xsetting_0AF1F161);
 * раскладка — из vsh/xregistry.h webMAN MOD, как и у xusers в account.h. */
#define GOWITHME_XSETTINGS_GET_LANGUAGE 10

/* Читает язык системы, один раз при загрузке. Что-то не нашлось — остаётся
 * английский. */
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
