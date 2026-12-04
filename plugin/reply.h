/* Ответ сервера на POST /ingest/v1/sessions: итог за игру для уведомления.
 *
 * Сервер отвечает построчно и для каждой новой записанной сессии присылает
 * totalSeconds — сколько человек наиграл в эту игру всего, уже с этой
 * сессией (docs/ingest-api-v1.md в репозитории server):
 *
 *   {"accepted":1,"duplicates":0,"rejected":[],"sessionsWatermark":"…",
 *    "sessions":[{"titleId":"…","titleName":"…","startedAt":"…",
 *                 "endedAt":"…","seconds":2820,"totalSeconds":43200}]}
 *
 * Разбора JSON здесь нет: нужны два числа и одна причина, и ищутся они по
 * именам полей.
 * Внутри названия игры такое имя встретиться не может — кавычки в значениях
 * экранированы.
 *
 * Ответ 200 ещё не значит «записано»: сервер принимает и отвергает строки
 * поштучно — утилиту вроде магазина homebrew он за игру не считает. Поэтому
 * для батча из одной сессии отсюда же берётся её судьба (accepted, rejected).
 *
 * Итог берётся, только когда ответ однозначен: принята ровно одна сессия и
 * totalSeconds в ответе один. Иначе чьё это число, не понять, и уведомление
 * обходится без итога. Тело приходит кусками (Transfer-Encoding: chunked), и
 * если граница куска легла посреди числа, за цифрами окажется не запятая и
 * не скобка — такое число тоже не берём.
 *
 * Чистые строки, проверяется хостовым тестом (tests/reply_test.c).
 */

#ifndef GOWITHME_REPLY_H
#define GOWITHME_REPLY_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

/* Следующее вхождение key в [p, end) или NULL. */
static const char *gowithme_reply_find(const char *p, const char *end, const char *key)
{
	size_t n = gowithme_strlen(key);

	for(; p + n <= end; p++)
		if(gowithme_strncmp(p, key, n) == 0) return p;

	return NULL;
}

/* Целое число сразу за p. Возвращает 1 и число, если за цифрами идёт то, чем
 * в JSON кончается значение; 0 — если цифр нет (null) или число оборвано. */
static int gowithme_reply_number(const char *p, const char *end, uint64_t *out)
{
	uint64_t v = 0;
	int digits = 0;

	while(p < end && *p == ' ') p++;

	for(; p < end && *p >= '0' && *p <= '9' && digits < 18; p++, digits++)
		v = v * 10 + (uint64_t)(*p - '0');

	if(!digits || p >= end || (*p != ',' && *p != '}')) return 0;

	*out = v;
	return 1;
}

/* Что сервер сделал с единственной сессией батча. Ответ 200 сам по себе не
 * значит «записано»: строки принимаются и отвергаются поштучно. */
#define GOWITHME_REPLY_UNKNOWN   0 /* ответ не разобрался — судим по коду */
#define GOWITHME_REPLY_RECORDED  1 /* записана */
#define GOWITHME_REPLY_DUPLICATE 2 /* уже была на сервере */
#define GOWITHME_REPLY_NOT_GAME  3 /* отвергнута: это не игра (магазин, утилита) */
#define GOWITHME_REPLY_REFUSED   4 /* отвергнута по другой причине */

/* Разбирает ответ на батч из одной сессии. reply — ответ целиком, вместе с
 * заголовками. *total получает итог за игру в секундах или 0, если сервер
 * его не назвал либо ответ неоднозначен. */
static int gowithme_reply_outcome(const char *reply, size_t len, uint32_t *total)
{
	static const char accepted_key[] = "\"accepted\":";
	static const char rejected_key[] = "\"rejected\":[";
	static const char total_key[]    = "\"totalSeconds\":";
	static const char not_game[]     = "\"reason\":\"non-game title\"";

	const char *end = reply + len;
	const char *body = gowithme_reply_find(reply, end, "\r\n\r\n");
	uint64_t accepted = 0, seconds = 0;

	*total = 0;

	if(!body) return GOWITHME_REPLY_UNKNOWN;

	const char *p = gowithme_reply_find(body, end, accepted_key);
	if(!p || !gowithme_reply_number(p + sizeof(accepted_key) - 1, end, &accepted))
		return GOWITHME_REPLY_UNKNOWN;

	if(accepted == 0)
	{
		p = gowithme_reply_find(body, end, rejected_key);
		if(!p) return GOWITHME_REPLY_UNKNOWN;

		p += sizeof(rejected_key) - 1;
		if(p >= end) return GOWITHME_REPLY_UNKNOWN;
		if(*p == ']') return GOWITHME_REPLY_DUPLICATE;

		return gowithme_reply_find(p, end, not_game) ? GOWITHME_REPLY_NOT_GAME
		                                             : GOWITHME_REPLY_REFUSED;
	}

	if(accepted != 1) return GOWITHME_REPLY_UNKNOWN;

	p = gowithme_reply_find(body, end, total_key);
	if(!p) return GOWITHME_REPLY_RECORDED;

	const char *value = p + sizeof(total_key) - 1;

	/* Второй totalSeconds — строк в ответе больше одной: чей итог, не понять. */
	if(gowithme_reply_find(value, end, total_key)) return GOWITHME_REPLY_RECORDED;

	if(gowithme_reply_number(value, end, &seconds))
		*total = seconds > 0xFFFFFFFFULL ? 0xFFFFFFFFu : (uint32_t)seconds;

	return GOWITHME_REPLY_RECORDED;
}

#endif /* GOWITHME_REPLY_H */
