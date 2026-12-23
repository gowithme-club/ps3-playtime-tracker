/* Session state machine.
 *
 * On every poll we compare what is running now with what was. Closing a
 * session puts into the queue a ready object for POST /ingest/v1/sessions,
 * exactly in the form in which it will go to the server, so nothing has
 * to be rebuilt on upload.
 *
 * The current unclosed session does not go into the queue: per the document the server
 * sees it through the heartbeat.
 *
 * Duration is computed as a difference of RTC ticks, not a difference of dates: the clock on
 * CFW consoles is often off and may jump, while the tick is monotonic.
 *
 * The session's start is kept as a **raw tick**: the clock correction appears only after a
 * server response, and a console that stood for a week without a network would otherwise
 * record the whole haul with wrong time forever. The first answer that comes while the
 * session lasts settles its start by the server's clock, once and for good: the heartbeat,
 * the snapshot and the queue line then all carry the same one, and so does a line sent twice
 * (record.h). Without an answer the line goes into the queue raw.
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
	/* The profile is remembered at session start: it can be switched without
	 * a reboot, and then the session must not be closed under someone else's name. */
	char     account[GOWITHME_ACCOUNT_MAX];
	/* Raw start tick, without correction. */
	uint64_t start_tick;
	/* The start by the server's clock, 0 until it is settled. */
	uint64_t start_final;
	/* The profile's number, 0 when vsh did not say. */
	int      user;
	int      active;
} gowithme_session_t;

/* The last closed session, only for the XMB notification.
 *
 * Closing wipes the whole session (gowithme_session_init), while the message is built
 * later, in the poll loop, where by then there is neither a title nor a duration.
 * Whoever read it clears the flag: it cannot be judged by the return value of
 * gowithme_session_update, which is also true at game start. */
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
	s->start_final = 0;
	s->user = 0;
	s->active = 0;
}

/* When the session started, by the server's clock as far as it is known. */
static uint64_t gowithme_session_start(const gowithme_session_t *s)
{
	return s->start_final ? s->start_final : gowithme_tick_correct(s->start_tick);
}

/* The server has just answered, and with that measured the clock again. Not
 * earlier, by the correction known when the game started (clock.h). */
static void gowithme_session_settle(gowithme_session_t *s)
{
	if(s->active && !s->start_final && gowithme_clock_fresh)
		s->start_final = gowithme_tick_correct(s->start_tick);
}

/* The queue line (record.h) of the session closed at tick (raw, like start_tick),
 * with a newline. The end is the start and the duration, never a stamp of its own:
 * a correction that has changed in between would move it against the start. */
static size_t gowithme_session_line(const gowithme_session_t *s, uint64_t tick,
                               char *line, size_t size)
{
	char started_at[GOWITHME_ISO_LEN];
	char ended_at[GOWITHME_ISO_LEN];

	const uint64_t start = s->start_final ? s->start_final : s->start_tick;
	const uint64_t played = tick - s->start_tick;

	gowithme_iso_from_tick(started_at, start);
	gowithme_iso_from_tick(ended_at, start + played);

	line[0] = s->start_final ? GOWITHME_LINE_FINAL : GOWITHME_LINE_RAW;

	size_t len = 1 + gowithme_build_session(line + 1, size - 2, s->account,
	                                   s->title_id, s->title, started_at, ended_at,
	                                   (uint32_t)(played / 1000000ULL));
	line[len++] = '\n';

	return len;
}

/* tick is raw, like start_tick. */
static void gowithme_session_close(gowithme_session_t *s, uint64_t tick)
{
	char line[GOWITHME_RECORD_MAX];

	if(!s->active) return;

	/* The clock was set back in the middle of a session: the tick difference would turn into a huge
	 * number, and the end would be before the start, and the server would reject such a line.
	 * We do not invent a duration. The last snapshot (checkpoint.h) was written
	 * while the clock was moving forward and is honestly measured: it is what goes into the queue, by the same
	 * route as after a shutdown in the middle of a game. No notification: the plugin
	 * does not know how long the session lasted. */
	if(tick < s->start_tick)
	{
		gowithme_checkpoint_recover();
		gowithme_session_init(s);
		return;
	}

	/* The title may fail to be determined: then the message has at least the title id. */
	gowithme_copy_str(gowithme_last_closed.title, sizeof(gowithme_last_closed.title),
	             s->title[0] ? s->title : s->title_id);
	gowithme_last_closed.seconds = (uint32_t)((tick - s->start_tick) / 1000000ULL);
	gowithme_last_closed.valid = 1;

	/* The snapshot is deleted after writing to the queue, not before: power lost between them
	 * gives the session twice with the same startedAt, and the server
	 * discards such a duplicate itself. The other way round it would be a loss. A line the
	 * disk did not take leaves the snapshot in place, and so does an earlier session's
	 * that is still there. */
	if(gowithme_queue_append(line, gowithme_session_line(s, tick, line, sizeof(line))) != 0)
		gowithme_checkpoint_kept = 1;
	else if(!gowithme_checkpoint_kept)
		gowithme_checkpoint_clear();

	gowithme_session_init(s);
}

/* Snapshot of the open session, every poll cycle (checkpoint.h). While not
 * even a second has passed, there is nothing to write: the server does not need such a session. */
static void gowithme_session_checkpoint(const gowithme_session_t *s)
{
	if(gowithme_checkpoint_kept) gowithme_checkpoint_recover();
	if(!s->active) return;

	uint64_t tick = gowithme_tick_raw();

	/* The clock was set back: the tick difference would turn into a huge number. */
	if(tick < s->start_tick + 1000000ULL) return;

	size_t len = gowithme_session_line(s, tick, gowithme_checkpoint_buf, GOWITHME_RECORD_MAX);

	gowithme_checkpoint_write(gowithme_checkpoint_buf, len);
}

/* Whether this is the open session's game, played by its profile. */
static int gowithme_session_is(const gowithme_session_t *s, const gowithme_game_t *game, int user)
{
	return s->active && gowithme_strcmp(s->title_id, game->title_id) == 0 &&
	       (user == s->user || !user || !s->user);
}

/* Called for every look at the screen: what was on it, whose profile was in and
 * when (a raw tick). Returns 1 if the state changed. */
static int gowithme_session_update(gowithme_session_t *s, const gowithme_game_t *game, int playing,
                              int user, uint64_t tick, const char *account_override)
{
	if(playing && gowithme_session_is(s, game, user)) return 0; /* same game */
	if(!s->active && !playing) return 0;             /* and before that the XMB */

	gowithme_session_close(s, tick);

	if(playing)
	{
		if(account_override && *account_override)
			gowithme_copy_str(s->account, sizeof(s->account), account_override);
		else
			gowithme_account_of(user, s->account, sizeof(s->account));

		gowithme_copy_str(s->title_id, sizeof(s->title_id), game->title_id);
		gowithme_copy_str(s->title, sizeof(s->title), game->title);
		s->start_tick = tick;
		s->start_final = 0;
		s->user = user;
		s->active = 1;
	}

	return 1;
}

#endif /* GOWITHME_SESSION_H */
