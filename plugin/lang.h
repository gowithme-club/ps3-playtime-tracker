/* The language a player reads: the console's system language, or English
 * where we have no translation.
 *
 * GOWITHME_LANG_* is the column of the string tables: the plugin's
 * notifications (messages.h) and the installer's screens
 * (installer/app/texts.h). Both are generated, one line per language.
 *
 * The PS3 numbers its languages twice. A game, the installer among them, reads
 * cellSysutil's CELL_SYSUTIL_SYSTEMPARAM_ID_LANG. The plugin lives inside vsh
 * and reads the setting from xRegistry (/setting/system/language, main.c),
 * where the first nine languages come in another order. Each numbering has its
 * map below; a code outside it is English.
 *
 * No vsh and no SDK here: tests/lang_test.c covers both maps.
 */

#ifndef GOWITHME_LANG_H
#define GOWITHME_LANG_H

/* English and Russian first, then in cellSysutil's order. */
enum
{
	GOWITHME_LANG_EN,
	GOWITHME_LANG_RU,
	GOWITHME_LANG_JA,
	GOWITHME_LANG_FR,
	GOWITHME_LANG_ES,
	GOWITHME_LANG_DE,
	GOWITHME_LANG_IT,
	GOWITHME_LANG_NL,
	GOWITHME_LANG_PT,
	GOWITHME_LANG_KO,
	GOWITHME_LANG_ZH_HANT,
	GOWITHME_LANG_ZH_HANS,
	GOWITHME_LANG_FI,
	GOWITHME_LANG_SV,
	GOWITHME_LANG_DA,
	GOWITHME_LANG_NB,
	GOWITHME_LANG_PL,
	GOWITHME_LANG_PT_BR,
	GOWITHME_LANG_TR,
	GOWITHME_LANG_COUNT
};

/* For status.txt and the logs. */
static const char *const gowithme_lang_tags[GOWITHME_LANG_COUNT] __attribute__((unused)) = {
	"en", "ru", "ja", "fr", "es", "de", "it", "nl", "pt", "ko",
	"zh-Hant", "zh-Hans", "fi", "sv", "da", "nb", "pl", "pt-BR", "tr",
};

/* cellSysutil (sysutil_common.h, CELL_SYSUTIL_LANG_*): 0 Japanese,
 * 1 English (US), 2 French ... 18 English (UK), 19 Turkish. */
static const unsigned char gowithme_lang_by_sysutil[] __attribute__((unused)) = {
	GOWITHME_LANG_JA, GOWITHME_LANG_EN, GOWITHME_LANG_FR, GOWITHME_LANG_ES,
	GOWITHME_LANG_DE, GOWITHME_LANG_IT, GOWITHME_LANG_NL, GOWITHME_LANG_PT,
	GOWITHME_LANG_RU, GOWITHME_LANG_KO, GOWITHME_LANG_ZH_HANT, GOWITHME_LANG_ZH_HANS,
	GOWITHME_LANG_FI, GOWITHME_LANG_SV, GOWITHME_LANG_DA, GOWITHME_LANG_NB,
	GOWITHME_LANG_PL, GOWITHME_LANG_PT_BR, GOWITHME_LANG_EN, GOWITHME_LANG_TR,
};

/* xRegistry: 0 German, 1 English (US), 2 Spanish ... 7 Russian, 8 Japanese;
 * from 9 on the same as cellSysutil. The series is webMAN MOD's
 * (include/init/language.h), which ends at 18 English (UK); 19 Turkish follows
 * cellSysutil. */
static const unsigned char gowithme_lang_by_xregistry[] __attribute__((unused)) = {
	GOWITHME_LANG_DE, GOWITHME_LANG_EN, GOWITHME_LANG_ES, GOWITHME_LANG_FR,
	GOWITHME_LANG_IT, GOWITHME_LANG_NL, GOWITHME_LANG_PT, GOWITHME_LANG_RU,
	GOWITHME_LANG_JA, GOWITHME_LANG_KO, GOWITHME_LANG_ZH_HANT, GOWITHME_LANG_ZH_HANS,
	GOWITHME_LANG_FI, GOWITHME_LANG_SV, GOWITHME_LANG_DA, GOWITHME_LANG_NB,
	GOWITHME_LANG_PL, GOWITHME_LANG_PT_BR, GOWITHME_LANG_EN, GOWITHME_LANG_TR,
};

/* The plugin's language, chosen once at load (main.c), and the setting's raw
 * value, -1 until read: status.txt shows both. */
static int gowithme_lang __attribute__((unused)) = GOWITHME_LANG_EN;
static int gowithme_lang_code __attribute__((unused)) = -1;

static __attribute__((unused)) int gowithme_lang_of_sysutil(int code)
{
	if(code < 0 || code >= (int)sizeof(gowithme_lang_by_sysutil)) return GOWITHME_LANG_EN;
	return gowithme_lang_by_sysutil[code];
}

static __attribute__((unused)) int gowithme_lang_of_xregistry(int code)
{
	if(code < 0 || code >= (int)sizeof(gowithme_lang_by_xregistry)) return GOWITHME_LANG_EN;
	return gowithme_lang_by_xregistry[code];
}

#endif /* GOWITHME_LANG_H */
