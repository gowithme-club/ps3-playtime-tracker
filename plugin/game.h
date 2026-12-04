/* Определение запущенной игры.
 *
 * Работает через интерфейс vsh-плагина game_plugin: он отдаёт и Title ID,
 * и человекочитаемое название, то есть PARAM.SFO разбирать не нужно.
 * Раскладка структуры и NID'ы взяты из webMAN MOD (GPLv3).
 *
 * Ничего из этого не линкуется статически — адреса ищутся в рантайме,
 * см. getNIDfunc в main.c.
 */

#ifndef GOWITHME_GAME_H
#define GOWITHME_GAME_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

#define GOWITHME_TITLE_ID_LEN 10 /* 9 символов + терминатор */
#define GOWITHME_TITLE_LEN    64

/* Буфер, который заполняет gameInfo: 0x114 байт,
 * +0x04 — Title ID, +0x14 — название. */
#define GOWITHME_GAMEINFO_SIZE   0x114
#define GOWITHME_GAMEINFO_ID_OFF 0x04
#define GOWITHME_GAMEINFO_TT_OFF 0x14

typedef struct
{
	char title_id[GOWITHME_TITLE_ID_LEN];
	char title[GOWITHME_TITLE_LEN];
} gowithme_game_t;

/* Индекс gameInfo в таблице методов game_plugin_interface. */
#define GOWITHME_GAMEINFO_VTABLE_INDEX 8

/* Наши собственные программы — экран состояния (app/) и установщик
 * (installer/) — такой же homebrew, и детект видит их ровно как игру. Без
 * этого исключения человек, открывший одну из них, чтобы проверить, работает
 * ли плагин, получил бы на сервере сессию с игрой «gowithme.club» — и тем
 * длиннее, чем дольше он в неё смотрит.
 *
 * Значения обязаны совпадать с APPID из app/Makefile и TITLE_ID из
 * installer/app/Makefile. */
#define GOWITHME_OWN_TITLE_ID       "GWMSTATS0"
#define GOWITHME_INSTALLER_TITLE_ID "GOWITHME0"

/* Возвращает 1, если игра запущена, и заполняет out. */
static int gowithme_get_game(gowithme_game_t *out)
{
	int (*GetCurrentRunningMode)(void);
	int (*View_Find)(const char *);
	void *(*plugin_GetInterface)(int, int);

	out->title_id[0] = out->title[0] = 0;

	GetCurrentRunningMode = getNIDfunc("vshmain", 0xEB757101);
	if(!GetCurrentRunningMode) return 0;

	/* 0 — мы на XMB. Проверка обязательна: во время установки PKG
	 * game_plugin тоже находится, и без неё детект даёт ложное срабатывание. */
	if(GetCurrentRunningMode() == 0) return 0;

	View_Find = getNIDfunc("paf", 0xF21655F3);
	plugin_GetInterface = getNIDfunc("paf", 0x23AFB290);
	if(!View_Find || !plugin_GetInterface) return 0;

	int view = View_Find("game_plugin");
	if(!view) return 0;

	void **iface = (void **)plugin_GetInterface(view, 1);
	if(!iface) return 0;

	int32_t (*gameInfo)(void *) = (int32_t (*)(void *))iface[GOWITHME_GAMEINFO_VTABLE_INDEX];
	if(!gameInfo) return 0;

	char info[GOWITHME_GAMEINFO_SIZE];
	for(size_t i = 0; i < sizeof(info); i++) info[i] = 0;

	if(gameInfo(info) < 0) return 0;

	gowithme_copy_str(out->title_id, sizeof(out->title_id), info + GOWITHME_GAMEINFO_ID_OFF);
	gowithme_copy_str(out->title,    sizeof(out->title),    info + GOWITHME_GAMEINFO_TT_OFF);

	/* Длинное название режется по байтам — не оставляем в хвосте половину
	 * символа: она ушла бы и на сервер, и в уведомление. */
	gowithme_utf8_trim(out->title, out->title + gowithme_strlen(out->title));

	/* Свои программы игрой не считаем — отвечаем так же, как на XMB. */
	if(gowithme_strcmp(out->title_id, GOWITHME_OWN_TITLE_ID) == 0 ||
	   gowithme_strcmp(out->title_id, GOWITHME_INSTALLER_TITLE_ID) == 0)
	{
		out->title_id[0] = out->title[0] = 0;
		return 0;
	}

	return out->title_id[0] ? 1 : 0;
}

#endif /* GOWITHME_GAME_H */
