/* Привязка консоли кодом: сервер выдаёт шестизначный код и секрет, человек
 * вводит код на сайте, а установщик раз в несколько секунд спрашивает, ввели
 * ли его. Секрет и становится ключом плагина.
 *
 * Контракт — docs/ingest-api-v1-client.md сервера: POST /ingest/v1/pair и
 * /ingest/v1/pair/poll, обычный HTTP.
 */

#ifndef GOWITHME_NET_H
#define GOWITHME_NET_H

#include <stddef.h>

#include "files.h"

/* Сеть поднимается один раз на запуск. */
void net_open(void);
void net_close(void);

/* Есть ли у консоли адрес в сети. */
int net_connected(void);

typedef struct
{
	char code[8];
	char secret[96];
	int interval;           /* секунд между вопросами */
} pairing_t;

/* HTTP-статус ответа (200 — код выдан) или отрицательный код ошибки сети.
 * firmware и cfw — из system.h: сервер покажет их поддержке, даже если
 * плагин так и не выйдет на связь. Пустые не шлются. */
int pair_start(const settings_t *server, const char *device, const char *console_id,
               const char *firmware, const char *cfw, pairing_t *out);

typedef enum
{
	POLL_PENDING,           /* код ещё не ввели */
	POLL_PAIRED,            /* ввели: секрет теперь ключ */
	POLL_EXPIRED,           /* код истёк или уже использован */
	POLL_UNREACHABLE        /* до сервера не достучались */
} poll_t;

/* profile_url — страница владельца, если сервер её назвал. */
poll_t pair_poll(const settings_t *server, const char *secret, char *profile_url, size_t size);

#endif /* GOWITHME_NET_H */
