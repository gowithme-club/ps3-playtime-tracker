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

/* Тело heartbeat. Обрезанное по размеру буфера тело — уже не JSON, и сервер
 * его отвергнет, поэтому размер взят по худшему случаю: имя профиля и
 * название игры целиком из управляющих символов, по шесть байт JSON на байт
 * значения (tests/record_test.c). */
#define GOWITHME_HEARTBEAT_MAX 1280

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

/* Целая сессия в строке очереди: от последнего `{"account":"` до конца.
 *
 * Строка очереди — один объект сессии. Если питание пропало посреди дозаписи,
 * обрывок остаётся без перевода строки, и следующая сессия дописывается прямо
 * за ним: `{"account":"A","titleId":"BLES0{"account":"B",…}`. Целиком такая
 * строка — не JSON; уйди она в батч, сервер отверг бы его весь, а отвергнутый
 * батч выбрасывается из очереди вместе с десятком целых сессий.
 *
 * Начало объекта внутри значения встретиться не может — кавычки в значениях
 * экранированы (json.h), — поэтому всё от последнего такого начала и есть
 * целая сессия, а перед ним обрывок. Возвращает NULL, если целой нет. */
static const char *gowithme_queue_line_session(const char *line, size_t len, size_t *out_len)
{
	static const char key[] = "{\"account\":\"";
	const size_t kl = sizeof(key) - 1;

	if(len <= kl || line[len - 1] != '}') return NULL;

	for(size_t i = len - kl; ; i--)
	{
		if(gowithme_strncmp(line + i, key, kl) == 0)
		{
			*out_len = len - i;
			return line + i;
		}
		if(!i) break;
	}

	return NULL;
}

/* Склеивает строки очереди в {"sessions":[...]}: из каждой строки берётся
 * целая сессия, обрывки пропускаются. Возвращает число сессий в батче. */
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

		size_t session_len = 0;
		const char *session = gowithme_queue_line_session(line, (size_t)(nl - line), &session_len);

		if(session)
		{
			if(count) p = gowithme_lit(p, end, ",");

			/* Сессия уже готовый JSON-объект — копируем как есть. */
			for(size_t i = 0; i < session_len && p < end - 1; i++) *p++ = session[i];
			*p = 0;
			count++;
		}

		line = nl + 1;
	}

	p = gowithme_lit(p, end, "]}");
	*out_len = (size_t)(p - out);

	return count;
}

/* Тело heartbeat. current пустой, если никто не играет, — так и задумано
 * документом: это признак «консоль включена, но игры нет». system — что
 * стоит на консоли (system.h); пустые поля не шлются, пустой объект тоже.
 * consoleId — анонимный идентификатор консоли (console_id.h); пустой тоже
 * не шлётся. */
static size_t gowithme_build_heartbeat(char *out, size_t out_size,
                                  const char *sent_at,
                                  int playing,
                                  const char *account,
                                  const char *title_id, const char *title,
                                  const char *started_at,
                                  const char *firmware, const char *cfw,
                                  const char *console_id)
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

	if(console_id[0])
	{
		p = gowithme_lit(p, end, ",");
		p = gowithme_json_kv(p, end, "consoleId", console_id);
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
