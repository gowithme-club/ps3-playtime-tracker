/* Host test of parsing the Date header from the server reply.
 *
 * The console clock is corrected from it, so a mistake here means sessions
 * with the wrong time for everyone whose RTC is off.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "clock.h"

static int failures = 0;

static void check_time(const char *what, const char *resp, int want_ok,
                       unsigned y, unsigned mo, unsigned d,
                       unsigned h, unsigned mi, unsigned se)
{
	gowithme_time_t t;
	memset(&t, 0, sizeof(t));

	int ok = gowithme_parse_http_date(resp, strlen(resp), &t);

	if(ok != want_ok)
	{
		printf("  FAIL %s: parse %s, expected %s\n", what,
		             ok ? "succeeded" : "failed", want_ok ? "success" : "rejection");
		failures++;
		return;
	}

	if(!want_ok) { printf("  ok   %s\n", what); return; }

	if(t.year == y && t.month == mo && t.day == d &&
	   t.hour == h && t.minute == mi && t.second == se)
	{
		printf("  ok   %s\n", what);
		return;
	}

	printf("  FAIL %s\n    got:      %04u-%02u-%02u %02u:%02u:%02u\n"
	             "    expected: %04u-%02u-%02u %02u:%02u:%02u\n",
	       what, t.year, t.month, t.day, t.hour, t.minute, t.second, y, mo, d, h, mi, se);
	failures++;
}

int main(void)
{
	printf("Date header:\n");

	check_time("ordinary reply",
	           "HTTP/1.1 200 OK\r\n"
	           "Server: nginx\r\n"
	           "Date: Sat, 16 Aug 2026 21:45:00 GMT\r\n"
	           "Content-Length: 42\r\n\r\n",
	           1, 2026, 8, 16, 21, 45, 0);

	check_time("Date as the first header",
	           "HTTP/1.1 200 OK\r\nDate: Mon, 01 Jan 2035 00:00:01 GMT\r\n\r\n",
	           1, 2035, 1, 1, 0, 0, 1);

	check_time("lower case",
	           "HTTP/1.1 200 OK\r\ndate: Tue, 31 Dec 2024 23:59:59 GMT\r\n\r\n",
	           1, 2024, 12, 31, 23, 59, 59);

	/* The value of someone else's header must not be taken for Date. */
	check_time("Last-Modified is not confused with Date",
	           "HTTP/1.1 200 OK\r\n"
	           "Last-Modified: Sat, 01 Jan 2000 00:00:00 GMT\r\n"
	           "Date: Sat, 16 Aug 2026 21:45:00 GMT\r\n\r\n",
	           1, 2026, 8, 16, 21, 45, 0);

	check_time("no header", "HTTP/1.1 200 OK\r\nServer: nginx\r\n\r\n", 0, 0,0,0,0,0,0);
	check_time("broken month",
	           "HTTP/1.1 200 OK\r\nDate: Sat, 16 Zzz 2026 21:45:00 GMT\r\n\r\n", 0, 0,0,0,0,0,0);
	check_time("truncated header",
	           "HTTP/1.1 200 OK\r\nDate: Sat, 16 Aug", 0, 0,0,0,0,0,0);
	check_time("year from the last century",
	           "HTTP/1.1 200 OK\r\nDate: Sat, 16 Aug 1999 21:45:00 GMT\r\n\r\n", 0, 0,0,0,0,0,0);

	printf("months:\n");
	{
		static const char *names[] = {"Jan","Feb","Mar","Apr","May","Jun",
		                              "Jul","Aug","Sep","Oct","Nov","Dec"};
		int ok = 1;
		for(int i = 0; i < 12; i++)
			if(gowithme_month_by_name(names[i]) != i + 1) ok = 0;
		if(gowithme_month_by_name("Xyz") != 0) ok = 0;

		if(ok) printf("  ok   all twelve and a rejection of garbage\n");
		else { printf("  FAIL month parsing\n"); failures++; }
	}

	printf("offset hysteresis:\n");
	{
		int ok = 1;

		/* The first measurement is accepted as is. */
		gowithme_clock_offset = 0; gowithme_clock_synced = 0;
		gowithme_clock_adopt(-59000000);
		if(!gowithme_clock_synced || gowithme_clock_offset != -59000000) ok = 0;

		/* A one-second jitter is ignored: this is the protection against duplicates. */
		gowithme_clock_adopt(-59000000 + 900000);
		if(gowithme_clock_offset != -59000000) ok = 0;
		gowithme_clock_adopt(-59000000 - 1000000);
		if(gowithme_clock_offset != -59000000) ok = 0;

		/* A real drift is accepted in full. */
		gowithme_clock_adopt(-62000000);
		if(gowithme_clock_offset != -62000000) ok = 0;

		if(ok) printf("  ok   jitter is damped, a real drift is accepted\n");
		else { printf("  FAIL hysteresis: offset %lld\n", (long long)gowithme_clock_offset); failures++; }
	}

	{
		/* A slow drift is not lost: the comparison is with the accepted value,
		 * so the difference accumulates and eventually crosses the threshold. */
		gowithme_clock_offset = 0; gowithme_clock_synced = 0;
		gowithme_clock_adopt(0);

		int64_t last = 0;
		for(int i = 1; i <= 4; i++) { last = (int64_t)i * 400000; gowithme_clock_adopt(last); }

		/* The point is not to catch up with the last measurement but that the error
		 * is bounded by the threshold: the correction is taken as soon as the accumulated
		 * difference crosses it. A slow clock drift is not lost. */
		int64_t err = last - gowithme_clock_offset;
		if(err < 0) err = -err;

		if(gowithme_clock_offset > 0 && err <= GOWITHME_CLOCK_HYSTERESIS_USEC)
			printf("  ok   the drift is picked up, the error is no more than the threshold\n");
		else { printf("  FAIL drift: offset %lld, lag %lld\n",
		              (long long)gowithme_clock_offset, (long long)err); failures++; }
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
