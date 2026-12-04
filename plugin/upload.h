/* Upload to the server.
 *
 * Two things from docs/ingest-api-v1-client.md:
 *   - POST /ingest/v1/sessions: a batch of closed sessions from the queue;
 *   - POST /ingest/v1/heartbeat: "who is playing right now", once in ~60 seconds.
 *
 * By the contract the response code is enough; the body is read only when sending
 * sessions, for the game total in the notification (reply.h). GET /sync and
 * catch-up by watermark are deliberately not implemented: our source of truth is
 * the queue file on the HDD, and the server is idempotent. Details in docs/DEVELOPMENT.md.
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
#include "console_id.h"
#include "reply.h"

#define GOWITHME_PATH_SESSIONS  "/ingest/v1/sessions"
#define GOWITHME_PATH_HEARTBEAT "/ingest/v1/heartbeat"

/* How much of the queue we send at once. The server limits (500 sessions, 1 MB)
 * are much higher, but there is no reason to keep such a buffer in the plugin. */
#define GOWITHME_BATCH_READ 4096
#define GOWITHME_BATCH_BODY 5120

static char gowithme_batch_lines[GOWITHME_BATCH_READ];
static char gowithme_batch_body[GOWITHME_BATCH_BODY];
static char gowithme_hb_body[GOWITHME_HEARTBEAT_MAX];

/* Shifts the timestamps in the chunk of queue that was read by the current clock correction.
 *
 * Sessions lie on disk in raw console time: offline there is nowhere to get
 * the correction, as it comes with the Date header, that is, only with the server's
 * response. By the time of upload the correction is already there, and it must be applied
 * to week-old sessions too. The case "the clock jumped while the console
 * stood without a network" is not cured by this: the console simply has no such information.
 */
static void gowithme_batch_fix_times(char *buf, size_t len)
{
	if(!gowithme_clock_synced) return;

	gowithme_times_shift(buf, len, gowithme_clock_offset);
}

/* Returns the HTTP code or GOWITHME_HTTP_ERR_*. 0 means there was nothing to send.
 *
 * outcome_out and total_out, if given, receive the session's fate by the server's
 * response (GOWITHME_REPLY_*) and the game total (how much the person has played
 * it in all), or 0. Both are known only when the batch had one
 * session: then the only line of the response is it. */
static int gowithme_upload_sessions(const gowithme_config_t *cfg, int *outcome_out,
                               uint32_t *total_out)
{
	size_t body_len = 0;
	uint32_t total = 0;
	int outcome = GOWITHME_REPLY_UNKNOWN;

	if(outcome_out) *outcome_out = outcome;
	if(total_out) *total_out = 0;

	uint64_t len = gowithme_queue_read(gowithme_batch_lines, sizeof(gowithme_batch_lines));
	if(!len) return 0;

	/* The queue holds raw console time: we add the correction here. */
	gowithme_batch_fix_times(gowithme_batch_lines, (size_t)len);

	int count = gowithme_batch_build(gowithme_batch_lines, (size_t)len,
	                            gowithme_batch_body, sizeof(gowithme_batch_body), &body_len);

	/* Not a single whole session: the read part is all fragments (record.h). We
	 * drop them, or they would stick at the head of the queue forever. */
	if(!count)
	{
		gowithme_queue_consume(len);
		return 0;
	}

	/* The queue lines that were read are already in the request body, and their buffer takes
	 * the server's response. After that we need only the length of what was read from the queue. */
	size_t reply_len = 0;

	int code = gowithme_http_exchange(cfg, GOWITHME_PATH_SESSIONS, gowithme_batch_body, body_len,
	                             gowithme_batch_lines, sizeof(gowithme_batch_lines),
	                             &reply_len, 1);

	gowithme_status_sessions(code);

	if(code == 200 && count == 1)
		outcome = gowithme_reply_outcome(gowithme_batch_lines, reply_len, &total);

	if(outcome_out) *outcome_out = outcome;
	if(total_out) *total_out = total;

	/* 200 means accepted. Retrying 400 and 413 is pointless: the body will not get better,
	 * and an endless retry would jam the queue for good. Everything else (network, 429,
	 * 5xx, 401) stays in the queue and we try later. */
	if(code == 200 || code == 400 || code == 413) gowithme_queue_consume(len);

	return code;
}

static int gowithme_send_heartbeat(const gowithme_config_t *cfg, const gowithme_session_t *s)
{
	char sent_at[GOWITHME_ISO_LEN];
	char started_at[GOWITHME_ISO_LEN];
	size_t len;

	gowithme_iso_from_tick(sent_at, gowithme_tick_now());

	/* The session holds a raw tick: we add the correction here, so that heartbeat
	 * always goes out with the freshest learned one. */
	gowithme_iso_from_tick(started_at, gowithme_tick_correct(s->start_tick));

	len = gowithme_build_heartbeat(gowithme_hb_body, sizeof(gowithme_hb_body), sent_at,
	                          s->active, s->account, s->title_id, s->title,
	                          started_at, gowithme_sys_firmware, gowithme_sys_cfw,
	                          gowithme_console_id);

	int code = gowithme_http_post(cfg, GOWITHME_PATH_HEARTBEAT, gowithme_hb_body, len);

	gowithme_status_hb(code);

	return code;
}

#endif /* GOWITHME_UPLOAD_H */
