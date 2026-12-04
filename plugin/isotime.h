/* Time in ISO 8601, which the server expects (docs/ingest-api-v1-client.md).
 *
 * Formatting is deliberately separate from the RTC: gowithme_iso_format works with plain
 * numbers and so is covered by a host test, while the thin wrapper over
 * cellRtcSetTick lives separately and is not built on the host.
 *
 * Below there is also the reverse conversion, from a stamp back to a tick, entirely
 * in integer arithmetic. It is needed to shift stamps already written
 * to the queue by a clock correction learned later (see upload.h).
 * It is built on the host too, so it is tested on real values
 * taken from a console.
 */

#ifndef GOWITHME_ISOTIME_H
#define GOWITHME_ISOTIME_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

/* "2026-07-05T18:30:00Z" + terminator */
#define GOWITHME_ISO_LEN 21

static void gowithme_pad2(char *out, unsigned v)
{
	out[0] = (char)('0' + (v / 10) % 10);
	out[1] = (char)('0' + v % 10);
}

/* The console clock returns UTC, so the suffix is always Z. */
static void gowithme_iso_format(char out[GOWITHME_ISO_LEN],
                           unsigned year, unsigned month, unsigned day,
                           unsigned hour, unsigned minute, unsigned second)
{
	out[0] = (char)('0' + (year / 1000) % 10);
	out[1] = (char)('0' + (year / 100) % 10);
	out[2] = (char)('0' + (year / 10) % 10);
	out[3] = (char)('0' + year % 10);
	out[4] = '-';
	gowithme_pad2(out + 5, month);
	out[7] = '-';
	gowithme_pad2(out + 8, day);
	out[10] = 'T';
	gowithme_pad2(out + 11, hour);
	out[13] = ':';
	gowithme_pad2(out + 14, minute);
	out[16] = ':';
	gowithme_pad2(out + 17, second);
	out[19] = 'Z';
	out[20] = 0;
}

/* An RTC tick is microseconds since 0001-01-01. From that date to 1970-01-01 there are
 * exactly 719162 days, hence the constant: 719162 * 86400 = 62135596800 seconds.
 * Verified on real trophy stamps from a console, see the host test. */
#define GOWITHME_DAYS_0001_TO_1970 719162
#define GOWITHME_USEC_PER_SEC      1000000ULL
#define GOWITHME_SEC_PER_DAY       86400ULL

/* Days from 1970-01-01 to y-m-d in the proleptic Gregorian calendar.
 * Hinnant's algorithm: no tables and no loops over years. */
static int64_t gowithme_days_from_civil(int64_t y, unsigned m, unsigned d)
{
	y -= (m <= 2);

	int64_t era = (y >= 0 ? y : y - 399) / 400;
	unsigned yoe = (unsigned)(y - era * 400);                      /* 0..399   */
	unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; /* 0..365   */
	unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;          /* 0..146096 */

	return era * 146097 + (int64_t)doe - 719468;
}

/* The reverse conversion, same algorithm. */
static void gowithme_civil_from_days(int64_t z, int64_t *y, unsigned *m, unsigned *d)
{
	z += 719468;

	int64_t era = (z >= 0 ? z : z - 146096) / 146097;
	unsigned doe = (unsigned)(z - era * 146097);
	unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
	unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
	unsigned mp  = (5 * doy + 2) / 153;

	*d = doy - (153 * mp + 2) / 5 + 1;
	*m = mp + (mp < 10 ? 3 : -9);
	*y = (int64_t)yoe + era * 400 + (*m <= 2);
}

/* Parses our own stamp. The format is fixed, so we read by offsets
 * and check the separators: garbage in the queue must not be shifted. */
static int gowithme_iso_parse(const char *s, unsigned out[6])
{
	static const int pos[6] = { 0, 5, 8, 11, 14, 17 };
	static const int wid[6] = { 4, 2, 2, 2, 2, 2 };

	if(s[4] != '-' || s[7] != '-' || s[10] != 'T' ||
	   s[13] != ':' || s[16] != ':' || s[19] != 'Z') return 0;

	for(int f = 0; f < 6; f++)
	{
		unsigned v = 0;
		for(int i = 0; i < wid[f]; i++)
		{
			char c = s[pos[f] + i];
			if(c < '0' || c > '9') return 0;
			v = v * 10 + (unsigned)(c - '0');
		}
		out[f] = v;
	}

	if(!out[1] || out[1] > 12 || !out[2] || out[2] > 31 ||
	   out[3] > 23 || out[4] > 59 || out[5] > 60) return 0;

	return 1;
}

/* Stamp to tick. Returns 0 if the stamp did not parse. */
static uint64_t gowithme_tick_from_iso(const char *s)
{
	unsigned f[6];

	if(!gowithme_iso_parse(s, f)) return 0;

	int64_t days = gowithme_days_from_civil((int64_t)f[0], f[1], f[2]) +
	               GOWITHME_DAYS_0001_TO_1970;

	uint64_t secs = (uint64_t)days * GOWITHME_SEC_PER_DAY +
	                (uint64_t)f[3] * 3600 + (uint64_t)f[4] * 60 + f[5];

	return secs * GOWITHME_USEC_PER_SEC;
}

/* Tick to stamp, without touching the RTC. */
static void gowithme_iso_from_tick_pure(char out[GOWITHME_ISO_LEN], uint64_t tick)
{
	uint64_t secs = tick / GOWITHME_USEC_PER_SEC;
	int64_t  days = (int64_t)(secs / GOWITHME_SEC_PER_DAY) - GOWITHME_DAYS_0001_TO_1970;
	unsigned rem  = (unsigned)(secs % GOWITHME_SEC_PER_DAY);

	int64_t y;
	unsigned m, d;

	gowithme_civil_from_days(days, &y, &m, &d);

	gowithme_iso_format(out, (unsigned)y, m, d, rem / 3600, (rem / 60) % 60, rem % 60);
}

/* Shifts a stamp in place. The stamp width does not change with the shift, so
 * the edit goes right in the buffer. Returns 0 if the stamp did not parse,
 * and then the buffer stays untouched.
 *
 * The stamp may sit in the middle of someone else's line (in JSON a quote follows it),
 * and the formatter writes the terminator as the twenty-first byte. So the byte
 * after the stamp is saved and put back. */
static int gowithme_iso_shift(char *iso, int64_t usec)
{
	uint64_t tick = gowithme_tick_from_iso(iso);

	if(!tick) return 0;

	int64_t moved = (int64_t)tick + usec;
	if(moved <= 0) return 0;

	char after = iso[GOWITHME_ISO_LEN - 1];
	gowithme_iso_from_tick_pure(iso, (uint64_t)moved);
	iso[GOWITHME_ISO_LEN - 1] = after;

	return 1;
}

/* Shifts by usec all startedAt and endedAt stamps in a chunk of session lines.
 *
 * The stamp width is fixed (20 characters), so the edit happens in place, without
 * rebuilding the line and without parsing JSON: we find the field name and shift what follows it.
 * A truncated or garbage stamp stays as is.
 *
 * Used by two: sending the queue (clock correction applied to raw time,
 * upload.h) and the snapshot of an open session (back to raw time, checkpoint.h). */
static void gowithme_times_shift(char *buf, size_t len, int64_t usec)
{
	static const char *keys[2] = { "\"startedAt\":\"", "\"endedAt\":\"" };
	static const size_t key_len[2] = { 13, 11 };

	if(!usec) return;

	for(size_t i = 0; i < len; i++)
	{
		for(int k = 0; k < 2; k++)
		{
			size_t kl = key_len[k];

			if(i + kl + GOWITHME_ISO_LEN - 1 > len) continue;
			if(gowithme_strncmp(buf + i, keys[k], kl) != 0) continue;

			gowithme_iso_shift(buf + i + kl, usec);

			i += kl + GOWITHME_ISO_LEN - 2; /* the loop will add one more */
			break;
		}
	}
}

#ifndef GOWITHME_HOST_TEST

#include <cell/rtc.h>

/* The raw console clock. Not to be used directly: it can be off by years,
 * the correction from the server's time is added by clock.h. */
static uint64_t gowithme_tick_raw(void)
{
	CellRtcTick t;
	cellRtcGetCurrentTick(&t); /* UTC */
	return t.tick;
}

static void gowithme_iso_from_tick(char out[GOWITHME_ISO_LEN], uint64_t tick)
{
	CellRtcTick t;
	CellRtcDateTime d;

	t.tick = tick;
	cellRtcSetTick(&d, &t);

	gowithme_iso_format(out, d.year, d.month, d.day, d.hour, d.minute, d.second);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_ISOTIME_H */
