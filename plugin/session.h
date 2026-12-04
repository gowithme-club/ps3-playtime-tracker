/* Машина состояний сессий.
 *
 * На каждом опросе сравниваем, что запущено сейчас, с тем, что было. Закрытие
 * сессии кладёт в очередь готовый объект для POST /ingest/v1/sessions —
 * ровно в том виде, в каком он уйдёт на сервер, чтобы при отправке ничего
 * не пересобирать.
 *
 * Текущая незакрытая сессия в очередь не попадает: по документу она видна
 * серверу через heartbeat.
 *
 * Длительность считается разностью тиков RTC, а не разностью дат: часы на
 * CFW-консолях нередко сбиты и могут скакнуть, а тик монотонен.
 *
 * Время сессии хранится **сырым тиком**, а не готовой меткой: поправка часов
 * появляется только после ответа сервера, и консоль, неделю простоявшая без
 * сети, иначе записала бы весь улов кривым временем навсегда. Метка собирается
 * в момент использования — в heartbeat с поправкой, в очередь без неё
 * (там её добавят при отправке).
 */

#ifndef GOWITHME_SESSION_H
#define GOWITHME_SESSION_H

#include <stdint.h>

#include "record.h"
#include "queue.h"
#include "checkpoint.h"
#include "account.h"

typedef struct
{
	char     title_id[GOWITHME_TITLE_ID_LEN];
	char     title[GOWITHME_TITLE_LEN];
	/* Профиль запоминается на старте сессии: сменить его можно без
	 * перезагрузки, и тогда закрывать сессию чужим именем нельзя. */
	char     account[GOWITHME_ACCOUNT_MAX];
	/* Сырой тик начала, без поправки. */
	uint64_t start_tick;
	int      active;
} gowithme_session_t;

/* Последняя закрытая сессия — только для уведомления в XMB.
 *
 * Закрытие затирает сессию целиком (gowithme_session_init), а сообщение собирается
 * уже в цикле опроса, где ни названия, ни длительности к тому моменту нет.
 * Флаг снимает тот, кто прочитал: показывать по возвращаемому значению
 * gowithme_session_update нельзя, оно истинно ещё и на старте игры. */
typedef struct
{
	char     title[GOWITHME_TITLE_LEN];
	uint32_t seconds;
	int      valid;
} gowithme_closed_session_t;

static gowithme_closed_session_t gowithme_last_closed;

static void gowithme_session_init(gowithme_session_t *s)
{
	s->title_id[0] = 0;
	s->title[0] = 0;
	s->account[0] = 0;
	s->start_tick = 0;
	s->active = 0;
}

/* Строка очереди для сессии, закрытой на tick (сырой, как и start_tick),
 * вместе с переводом строки. Без correct метки сырые — так их ждёт очередь;
 * с ним поправлены, это нужно снимку (checkpoint.h). Длительность — всегда
 * разность сырых тиков. */
static size_t gowithme_session_line(const gowithme_session_t *s, uint64_t tick, int correct,
                               char *line, size_t size)
{
	char started_at[GOWITHME_ISO_LEN];
	char ended_at[GOWITHME_ISO_LEN];

	gowithme_iso_from_tick(started_at, correct ? gowithme_tick_correct(s->start_tick) : s->start_tick);
	gowithme_iso_from_tick(ended_at, correct ? gowithme_tick_correct(tick) : tick);

	uint32_t seconds = (uint32_t)((tick - s->start_tick) / 1000000ULL);

	size_t len = gowithme_build_session(line, size - 1, s->account,
	                               s->title_id, s->title,
	                               started_at, ended_at, seconds);
	line[len++] = '\n';

	return len;
}

/* tick — сырой, как и start_tick. Обе метки уходят в очередь без поправки. */
static void gowithme_session_close(gowithme_session_t *s, uint64_t tick)
{
	char line[GOWITHME_RECORD_MAX];

	if(!s->active) return;

	/* Часы переставили назад посреди сессии: разность тиков ушла бы в огромное
	 * число, а конец оказался бы раньше начала, и сервер такую строку отверг
	 * бы. Длительность не выдумываем. Последний снимок (checkpoint.h) писался,
	 * пока часы шли вперёд, и измерен честно — он и уходит в очередь, тем же
	 * путём, что после выключения посреди игры. Уведомления нет: сколько
	 * длилась сессия, плагин не знает. */
	if(tick < s->start_tick)
	{
		gowithme_checkpoint_recover();
		gowithme_session_init(s);
		return;
	}

	/* Название может не определиться — тогда в сообщении хотя бы title id. */
	gowithme_copy_str(gowithme_last_closed.title, sizeof(gowithme_last_closed.title),
	             s->title[0] ? s->title : s->title_id);
	gowithme_last_closed.seconds = (uint32_t)((tick - s->start_tick) / 1000000ULL);
	gowithme_last_closed.valid = 1;

	gowithme_queue_append(line, gowithme_session_line(s, tick, 0, line, sizeof(line)));

	/* Снимок удаляется после записи в очередь, не до: пропавшее между ними
	 * питание даст сессию дважды с одним startedAt, а такой дубль сервер
	 * отбрасывает сам. Наоборот — потерю. */
	gowithme_checkpoint_clear();

	gowithme_session_init(s);
}

/* Снимок открытой сессии, каждым циклом опроса (checkpoint.h). Пока не
 * набежало и секунды, писать нечего: такая сессия серверу не нужна. */
static void gowithme_session_checkpoint(const gowithme_session_t *s)
{
	if(!s->active) return;

	uint64_t tick = gowithme_tick_raw();

	/* Часы переставили назад — разность тиков ушла бы в огромное число. */
	if(tick < s->start_tick + 1000000ULL) return;

	int correct = gowithme_clock_synced;

	gowithme_checkpoint_buf[0] = correct ? GOWITHME_CHECKPOINT_CORRECTED : GOWITHME_CHECKPOINT_RAW;

	size_t len = gowithme_session_line(s, tick, correct,
	                              gowithme_checkpoint_buf + 1, GOWITHME_RECORD_MAX);

	gowithme_checkpoint_write(gowithme_checkpoint_buf, len + 1);
}

/* Вызывается на каждом опросе. Возвращает 1, если состояние изменилось. */
static int gowithme_session_update(gowithme_session_t *s, const gowithme_game_t *game,
                              int playing, const char *account_override)
{
	uint64_t tick = gowithme_tick_raw();
	const char *id = playing ? game->title_id : "";

	if(s->active && gowithme_strcmp(s->title_id, id) == 0) return 0; /* та же игра */
	if(!s->active && !playing) return 0;                        /* и раньше XMB */

	gowithme_session_close(s, tick);

	if(playing)
	{
		if(account_override && *account_override)
			gowithme_copy_str(s->account, sizeof(s->account), account_override);
		else
			gowithme_account_detect(s->account, sizeof(s->account));

		gowithme_copy_str(s->title_id, sizeof(s->title_id), game->title_id);
		gowithme_copy_str(s->title, sizeof(s->title), game->title);
		s->start_tick = tick;
		s->active = 1;
	}

	return 1;
}

#endif /* GOWITHME_SESSION_H */
