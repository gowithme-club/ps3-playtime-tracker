/* Что показывает установщик: по экрану за раз, на языке консоли (русский,
 * иначе английский). Экраны те же, что у установщика для Switch
 * (switch-playtime-tracker/installer/source/screens.cpp), кнопки — PlayStation.
 *
 * Как и canvas.h, без консольного: снимки экранов собираются на компьютере.
 */

#ifndef GOWITHME_SCREENS_H
#define GOWITHME_SCREENS_H

#include "canvas.h"

typedef enum
{
	SCREEN_WELCOME,         /* что это, для ещё не привязанной консоли */
	SCREEN_INSTALLING,      /* плагин копируется на диск */
	SCREEN_CONNECTING,      /* просим у сервера код */
	SCREEN_PAIRING,         /* код и его QR */
	SCREEN_LINKED,          /* у консоли есть ключ */
	SCREEN_CONFIRM_REMOVE,
	SCREEN_REMOVED,
	SCREEN_FAILED,
	SCREEN_HELP             /* куда писать, QR-кодами */
} screen_id_t;

/* Почему показан SCREEN_FAILED: экран говорит, что с этим делать. */
typedef enum
{
	FAILURE_NONE,
	FAILURE_INSTALL,        /* плагин не записался */
	FAILURE_OFFLINE,        /* до сервера не достучаться */
	FAILURE_REFUSED         /* сервер ответил, но не кодом */
} failure_t;

#define WELCOME_PAGES 2

typedef struct
{
	int ru;
	int circle_enter;            /* подтверждение — ○ (японские консоли), отмена — ✕ */
	int hen;                     /* после перезагрузки HEN включают заново */
	screen_id_t screen;
	int welcome_page;
	const char *version;

	int plugin_running;          /* плагин загружен в XMB и работает */

	char code[8];                /* шесть цифр */
	char pair_url[192];          /* куда ведёт QR-код */
	char pair_address[96];       /* что набрать вручную, «gowithme.club/ps3» */
	int seconds_left;            /* до смены кода */
	int retrying;                /* прошлый опрос не дошёл до сервера */

	char profile_url[192];       /* страница владельца; пусто, пока неизвестна */

	failure_t failure;
	char failure_detail[48];     /* код ошибки или HTTP-статус, для поддержки */

	screen_id_t help_from;       /* откуда открыта помощь и куда из неё назад */
} screen_state_t;

typedef struct
{
	font_t regular, bold;
	image_t wordmark;
	/* Сервисы, на которые ведёт помощь, их собственными знаками. */
	image_t telegram, discord, github;
} assets_t;

/* Предлагает ли помощь привязать заново и удалить плагин: только открытая с
 * экрана привязанной консоли. */
int help_manages(const screen_state_t *state);

void draw_screen(canvas_t *c, const assets_t *assets, const screen_state_t *state);

#endif /* GOWITHME_SCREENS_H */
