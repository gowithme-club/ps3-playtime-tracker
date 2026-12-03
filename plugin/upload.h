/* Отправка на сервер.
 *
 * Две вещи из docs/ingest-api-v1-client.md:
 *   - POST /ingest/v1/sessions — батч закрытых сессий из очереди;
 *   - POST /ingest/v1/heartbeat — «кто играет прямо сейчас», раз в ~60 секунд.
 *
 * Тело ответа не разбирается: по контракту достаточно кода. GET /sync и
 * дозаливка по watermark не реализованы намеренно — источник истины у нас
 * файл очереди на HDD, а сервер идемпотентен. Подробности в docs/DEVELOPMENT.ru.md.
 */

#ifndef GOWITHME_UPLOAD_H
#define GOWITHME_UPLOAD_H

#include <stdint.h>
#include <stddef.h>

#include "config.h"
#include "http.h"
#include "queue.h"
#include "session.h"
#include "system.h"

#define GOWITHME_PATH_SESSIONS  "/ingest/v1/sessions"
#define GOWITHME_PATH_HEARTBEAT "/ingest/v1/heartbeat"

/* Сколько очереди отправляем за раз. Лимиты сервера (500 сессий, 1 МБ)
 * сильно выше, но держать такой буфер в плагине незачем. */
#define GOWITHME_BATCH_READ 4096
#define GOWITHME_BATCH_BODY 5120

static char gowithme_batch_lines[GOWITHME_BATCH_READ];
static char gowithme_batch_body[GOWITHME_BATCH_BODY];
static char gowithme_hb_body[GOWITHME_RECORD_MAX];

/* Сдвигает метки времени в прочитанном куске очереди на текущую поправку часов.
 *
 * На диск сессии ложатся сырым временем консоли: в офлайне поправку взять
 * неоткуда — она приходит с заголовком Date, то есть только вместе с ответом
 * сервера. К моменту отправки поправка уже есть, и применить её надо в том
 * числе к сессиям недельной давности. Случай «часы прыгнули, пока консоль
 * стояла без сети» этим не лечится — такой информации на консоли просто нет.
 */
static void gowithme_batch_fix_times(char *buf, size_t len)
{
	if(!gowithme_clock_synced) return;

	gowithme_times_shift(buf, len, gowithme_clock_offset);
}

/* Склеивает строки очереди в {"sessions":[...]}.
 * Возвращает число сессий в батче. */
static int gowithme_batch_build(const char *lines, size_t lines_len,
                           char *out, size_t out_size, size_t *out_len)
{
	char *p = out;
	const char *end = out + out_size;
	int count = 0;

	p = gowithme_lit(p, end, "{\"sessions\":[");

	const char *line = lines;
	const char *stop = lines + lines_len;

	while(line < stop)
	{
		const char *nl = line;
		while(nl < stop && *nl != '\n') nl++;

		if(nl > line)
		{
			if(count) p = gowithme_lit(p, end, ",");

			/* Строка уже готовый JSON-объект — копируем как есть. */
			for(const char *q = line; q < nl && p < end - 1; q++) *p++ = *q;
			*p = 0;
			count++;
		}

		line = nl + 1;
	}

	p = gowithme_lit(p, end, "]}");
	*out_len = (size_t)(p - out);

	return count;
}

/* Возвращает HTTP-код или GOWITHME_HTTP_ERR_*. 0 — отправлять было нечего. */
static int gowithme_upload_sessions(const gowithme_config_t *cfg)
{
	size_t body_len = 0;

	uint64_t len = gowithme_queue_read(gowithme_batch_lines, sizeof(gowithme_batch_lines));
	if(!len) return 0;

	/* В очереди сырое время консоли — поправку добавляем здесь. */
	gowithme_batch_fix_times(gowithme_batch_lines, (size_t)len);

	int count = gowithme_batch_build(gowithme_batch_lines, (size_t)len,
	                            gowithme_batch_body, sizeof(gowithme_batch_body), &body_len);
	if(!count) return 0;

	int code = gowithme_http_post(cfg, GOWITHME_PATH_SESSIONS, gowithme_batch_body, body_len);

	gowithme_status_sessions(code);

	/* 200 — принято. 400 и 413 повторять бессмысленно: тело не станет лучше,
	 * а вечный ретрай намертво заклинит очередь. Всё остальное (сеть, 429,
	 * 5xx, 401) оставляем в очереди и пробуем позже. */
	if(code == 200 || code == 400 || code == 413) gowithme_queue_consume(len);

	return code;
}

static int gowithme_send_heartbeat(const gowithme_config_t *cfg, const gowithme_session_t *s)
{
	char sent_at[GOWITHME_ISO_LEN];
	char started_at[GOWITHME_ISO_LEN];
	size_t len;

	gowithme_iso_from_tick(sent_at, gowithme_tick_now());

	/* Сессия хранит сырой тик: поправку добавляем здесь, чтобы heartbeat
	 * всегда уходил с самой свежей из выученных. */
	gowithme_iso_from_tick(started_at, gowithme_tick_correct(s->start_tick));

	len = gowithme_build_heartbeat(gowithme_hb_body, sizeof(gowithme_hb_body), sent_at,
	                          s->active, s->account, s->title_id, s->title,
	                          started_at, gowithme_sys_firmware, gowithme_sys_cfw);

	int code = gowithme_http_post(cfg, GOWITHME_PATH_HEARTBEAT, gowithme_hb_body, len);

	gowithme_status_hb(code);

	return code;
}

#endif /* GOWITHME_UPLOAD_H */
