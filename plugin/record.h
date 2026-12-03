/* Сборка тел запросов к серверу — по docs/ingest-api-v1-client.md.
 *
 * Две штуки:
 *   - объект закрытой сессии; такие строки копятся в очереди на диске
 *     и потом склеиваются в батч POST /ingest/v1/sessions;
 *   - тело heartbeat со списком того, во что играют прямо сейчас.
 *
 * Всё это чистые строки, поэтому проверяется на хосте.
 */

#ifndef GOWITHME_RECORD_H
#define GOWITHME_RECORD_H

#include <stdint.h>
#include <stddef.h>

#include "json.h"
#include "isotime.h"
#include "clock.h"

#define GOWITHME_PLATFORM "ps3"

/* Одна сессия из очереди помещается сюда с запасом на длинное название. */
#define GOWITHME_RECORD_MAX 512

/* Объект закрытой сессии. Обязательные поля по документу: account, title,
 * platform, startedAt, endedAt; titleId желателен. */
static size_t gowithme_build_session(char *out, size_t out_size,
                                const char *account,
                                const char *title_id, const char *title,
                                const char *started_at, const char *ended_at,
                                uint32_t seconds)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "account", account);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "titleId", title_id);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "title", title);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "startedAt", started_at);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "endedAt", ended_at);
	p = gowithme_lit(p, end, ",\"seconds\":");
	p = gowithme_u64(p, end, seconds);
	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

/* Тело heartbeat. current пустой, если никто не играет, — так и задумано
 * документом: это признак «консоль включена, но игры нет». system — что
 * стоит на консоли (system.h); пустые поля не шлются, пустой объект тоже. */
static size_t gowithme_build_heartbeat(char *out, size_t out_size,
                                  const char *sent_at,
                                  int playing,
                                  const char *account,
                                  const char *title_id, const char *title,
                                  const char *started_at,
                                  const char *firmware, const char *cfw)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "sentAt", sent_at);
	p = gowithme_lit(p, end, ",\"current\":[");

	if(playing)
	{
		p = gowithme_lit(p, end, "{");
		p = gowithme_json_kv(p, end, "account", account);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "titleId", title_id);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "titleName", title);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "startedAt", started_at);
		p = gowithme_lit(p, end, "}");
	}

	p = gowithme_lit(p, end, "]");

	if(firmware[0] || cfw[0])
	{
		p = gowithme_lit(p, end, ",\"system\":{");
		if(firmware[0]) p = gowithme_json_kv(p, end, "firmware", firmware);
		if(firmware[0] && cfw[0]) p = gowithme_lit(p, end, ",");
		if(cfw[0]) p = gowithme_json_kv(p, end, "cfw", cfw);
		p = gowithme_lit(p, end, "}");
	}

	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

/* Тело POST /ingest/v1/trophies — полное состояние одного сета.
 * Собирается в три приёма, потому что список трофеев читается из файла
 * поштучно и целиком в памяти не лежит. */
static size_t gowithme_trophies_begin(char *out, size_t out_size,
                                 const char *account, const char *set_id,
                                 const char *title)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, "{");
	p = gowithme_json_kv(p, end, "account", account);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "platform", GOWITHME_PLATFORM);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "setId", set_id);

	/* Название знаем только если сет принадлежит текущей игре: из TROPUSR.DAT
	 * его не достать, а TROPCONF.SFM по документу разбирать не нужно —
	 * сервер дообогащает данные через PSN по setId. */
	if(title && *title)
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "title", title);
	}

	p = gowithme_lit(p, end, ",\"trophies\":[");
	return (size_t)(p - out);
}

static size_t gowithme_trophies_add(char *out, size_t out_size, size_t len,
                               int first, uint32_t id, const char *earned_at)
{
	char *p = out + len;
	const char *end = out + out_size;

	if(!first) p = gowithme_lit(p, end, ",");

	p = gowithme_lit(p, end, "{\"id\":");
	p = gowithme_u64(p, end, id);
	p = gowithme_lit(p, end, ",");
	p = gowithme_json_kv(p, end, "earnedAt", earned_at);
	p = gowithme_lit(p, end, "}");

	return (size_t)(p - out);
}

static size_t gowithme_trophies_end(char *out, size_t out_size, size_t len)
{
	char *p = gowithme_lit(out + len, out + out_size, "]}");
	return (size_t)(p - out);
}

#endif /* GOWITHME_RECORD_H */
