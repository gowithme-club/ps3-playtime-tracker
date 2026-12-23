/* Clock correction from the server's time.
 *
 * On CFW consoles the clock lies: dead battery, no synchronization, manual
 * setting "so that the game starts". The server rejects such records (a timestamp
 * from the future), and the client never learns of it: it does not read rejections in the response body.
 *
 * So we take the time from the server. Not from the body: every HTTP response already
 * has the standard Date header, which any server sends. It is enough to find the
 * substring in what was read anyway: no JSON parser, no changes
 * to the contract.
 *
 * The offset is computed once, on the first response, and applied to all stamps.
 * Date parsing is separate from the RTC and is covered by a host test.
 */

#ifndef GOWITHME_CLOCK_H
#define GOWITHME_CLOCK_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "isotime.h"

typedef struct
{
	unsigned year, month, day, hour, minute, second;
} gowithme_time_t;

static int gowithme_month_by_name(const char *m)
{
	static const char names[] = "JanFebMarAprMayJunJulAugSepOctNovDec";

	for(int i = 0; i < 12; i++)
		if(m[0] == names[i * 3] && m[1] == names[i * 3 + 1] && m[2] == names[i * 3 + 2])
			return i + 1;

	return 0;
}

static unsigned gowithme_num(const char *s, int len)
{
	unsigned v = 0;
	for(int i = 0; i < len; i++)
	{
		if(s[i] < '0' || s[i] > '9') return 0;
		v = v * 10 + (unsigned)(s[i] - '0');
	}
	return v;
}

/* Finds the Date header in a response and splits it into fields.
 * Format per RFC 7231: "Date: Sat, 16 Aug 2026 21:45:00 GMT".
 * Returns 1 on success. */
static int gowithme_parse_http_date(const char *resp, size_t len, gowithme_time_t *out)
{
	/* Look for the start of a header line, not any occurrence of the word. */
	const char *p = NULL;

	for(size_t i = 0; i + 6 < len; i++)
	{
		int line_start = (i == 0) || (resp[i - 1] == '\n');
		if(!line_start) continue;

		if((resp[i] == 'D' || resp[i] == 'd') &&
		   (resp[i + 1] == 'a' || resp[i + 1] == 'A') &&
		   (resp[i + 2] == 't' || resp[i + 2] == 'T') &&
		   (resp[i + 3] == 'e' || resp[i + 3] == 'E') &&
		   resp[i + 4] == ':')
		{
			p = resp + i + 5;
			break;
		}
	}

	if(!p) return 0;

	while(*p == ' ') p++;

	/* Skip the weekday with the comma: "Sat, " */
	while(*p && *p != ',' && *p != ' ') p++;
	if(*p == ',') p++;
	while(*p == ' ') p++;

	/* Then strictly: DD Mon YYYY HH:MM:SS */
	if((size_t)(p - resp) + 20 > len) return 0;

	out->day = gowithme_num(p, 2);
	int month = gowithme_month_by_name(p + 3);
	out->month = (unsigned)month;
	out->year = gowithme_num(p + 7, 4);
	out->hour = gowithme_num(p + 12, 2);
	out->minute = gowithme_num(p + 15, 2);
	out->second = gowithme_num(p + 18, 2);

	if(!month || !out->day || out->day > 31 || out->year < 2000 ||
	   out->hour > 23 || out->minute > 59 || out->second > 60)
		return 0;

	return 1;
}

/* Offset of the console clock relative to the server, in microseconds.
 * Signed: the clock can run slow or fast. */
static int64_t gowithme_clock_offset = 0;
static int gowithme_clock_synced = 0;

/* Measured in the present cycle (main.c). A session is dated for good only then: the
 * player may have set the console's clock since any earlier answer. */
static int gowithme_clock_fresh = 0;

/* Both the Date header and the console clock have one-second resolution and
 * are measured with a gap. So even a perfectly synchronized clock gives an offset
 * jumping between two adjacent integers, depending on where each
 * of them fell inside its second.
 *
 * This jitter must not be accepted: a stamp corrected at two moments would come out
 * a second apart, and the server would take one session for two (record.h).
 *
 * Drift is not lost: the comparison is against the accepted value, not against
 * the previous measurement, so a clock that really runs away accumulates the difference until it
 * crosses the threshold, and then the correction is taken in full.
 */
#define GOWITHME_CLOCK_HYSTERESIS_USEC 1000000

static void gowithme_clock_adopt(int64_t new_offset)
{
	if(!gowithme_clock_synced)
	{
		gowithme_clock_offset = new_offset;
		gowithme_clock_synced = 1;
		return;
	}

	int64_t delta = new_offset - gowithme_clock_offset;
	if(delta < 0) delta = -delta;

	if(delta <= GOWITHME_CLOCK_HYSTERESIS_USEC) return;

	gowithme_clock_offset = new_offset;
}

#ifndef GOWITHME_HOST_TEST

static uint64_t gowithme_tick_from_time(const gowithme_time_t *t)
{
	CellRtcDateTime d;
	CellRtcTick tick;

	d.year = (unsigned short)t->year;
	d.month = (unsigned short)t->month;
	d.day = (unsigned short)t->day;
	d.hour = (unsigned short)t->hour;
	d.minute = (unsigned short)t->minute;
	d.second = (unsigned short)t->second;
	d.microsecond = 0;

	cellRtcGetTick(&d, &tick);
	return tick.tick;
}

/* Called with the server's response and the raw tick at which it arrived. */
static void gowithme_clock_sync(const char *resp, size_t len, uint64_t local_tick)
{
	gowithme_time_t t;

	if(!gowithme_parse_http_date(resp, len, &t)) return;

	uint64_t server_tick = gowithme_tick_from_time(&t);

	gowithme_clock_adopt((int64_t)server_tick - (int64_t)local_tick);
	gowithme_clock_fresh = 1;
}

/* Correction applied to an arbitrary tick. Separate from gowithme_tick_now,
 * because times from the past need correcting too: a session closed
 * offline is recorded with the raw clock, and the correction appears only when the
 * console sees the server again. */
static uint64_t gowithme_tick_correct(uint64_t raw)
{
	if(!gowithme_clock_synced) return raw;

	int64_t corrected = (int64_t)raw + gowithme_clock_offset;
	return (corrected > 0) ? (uint64_t)corrected : raw;
}

/* Time with the correction: the rest of the code uses it. */
static uint64_t gowithme_tick_now(void)
{
	return gowithme_tick_correct(gowithme_tick_raw());
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CLOCK_H */
