/* Анонимный идентификатор консоли — поле consoleId в heartbeat.
 *
 * Счёт на сервере ведётся по устройству. Консоль, которую подключили заново
 * — после переустановки плагина, сброса или отвязки на сайте, — сервер по
 * этому полю узнаёт и возвращает ей прежнее устройство с историей, а не
 * заводит второе, где те же вечера посчитались бы ещё раз.
 *
 * Источник — open PSID: системный вызов 872, шестнадцать байт, как читает
 * его webMAN MOD (include/feat/idps.h). На сервер уходит не он, а первые
 * шестнадцать байт SHA-256 от строки с постоянным префиксом — 32 строчных
 * шестнадцатеричных символа, как у трекеров PS5 и Switch. Сам PSID консоль
 * не покидает, и по хешу его не восстановить. IDPS плагин не читает вовсе.
 *
 * Не прочитали или пришли одни нули — поля в heartbeat нет. В status.txt
 * идентификатор не пишется.
 *
 * Строка из PSID считается отдельно от системного вызова и проверяется
 * хостовым тестом (tests/console_id_test.c).
 */

#ifndef GOWITHME_CONSOLE_ID_H
#define GOWITHME_CONSOLE_ID_H

#include <stdint.h>
#include <stddef.h>

#include "sha256.h"

#define GOWITHME_PSID_SIZE 16

/* 32 символа и терминатор. */
#define GOWITHME_CONSOLE_ID_LEN 33

/* Менять нельзя: с другим префиксом все консоли станут для сервера новыми. */
#define GOWITHME_CONSOLE_ID_SEED "gowithme.club/ps3-console/v1:"

/* PSID берётся побайтно, в том порядке, в каком он лежит в памяти: от
 * порядка байтов в слове строка зависеть не должна. Возвращает 1, если
 * идентификатор получен; иначе out — пустая строка. */
static int gowithme_console_id_text(char out[GOWITHME_CONSOLE_ID_LEN],
                                    const uint8_t psid[GOWITHME_PSID_SIZE])
{
	static const char hex[] = "0123456789abcdef";
	uint8_t seed[sizeof(GOWITHME_CONSOLE_ID_SEED) - 1 + GOWITHME_PSID_SIZE * 2];
	uint8_t digest[GOWITHME_SHA256_SIZE];
	uint8_t any = 0;
	size_t n = 0, i;

	out[0] = 0;

	for(i = 0; i < GOWITHME_PSID_SIZE; i++) any |= psid[i];
	if(!any) return 0;

	for(const char *p = GOWITHME_CONSOLE_ID_SEED; *p; p++) seed[n++] = (uint8_t)*p;

	for(i = 0; i < GOWITHME_PSID_SIZE; i++)
	{
		seed[n++] = (uint8_t)hex[psid[i] >> 4];
		seed[n++] = (uint8_t)hex[psid[i] & 0xF];
	}

	gowithme_sha256(seed, n, digest);

	for(i = 0; i < 16; i++)
	{
		out[i * 2]     = hex[digest[i] >> 4];
		out[i * 2 + 1] = hex[digest[i] & 0xF];
	}
	out[32] = 0;

	return 1;
}

#ifndef GOWITHME_HOST_TEST

#include <sys/syscall.h>

static char gowithme_console_id[GOWITHME_CONSOLE_ID_LEN];

/* Один раз на старте: за время работы идентификатор не меняется. */
static void gowithme_console_id_read(void)
{
	/* Два слова, как у webMAN: ядро пишет шестнадцать байт по этому адресу.
	 * Массив статический — без инициализатора на стеке, как в system.h. */
	static uint64_t psid[2];

	system_call_1(872, (uint64_t)(uint32_t)psid);

	if((int32_t)p1 == 0)
		gowithme_console_id_text(gowithme_console_id, (const uint8_t *)psid);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CONSOLE_ID_H */
