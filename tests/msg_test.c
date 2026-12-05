/* Host test of the XMB notification texts.
 *
 * The message is seen by a person at the TV, and checking it on the console costs
 * a reboot, so the format is caught here, before the plugin is built. English and
 * Russian word for word; every other language for width, whole characters and
 * the buffer (the translations themselves are checked by tests/lang_test.c).
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "msg.h"

/* GOWITHME_TITLE_LEN from game.h. game.h itself cannot be included here: it pulls in vsh,
 * and stubs are not worth it for a single constant. */
#define TITLE_MAX 64

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got: %s\n    expected: %s\n", what, got, want);
	failures++;
}

static const char *session(char *buf, size_t size, const char *title,
                           uint32_t seconds, uint32_t total, int net_ready, int code)
{
	gowithme_msg_session(buf, size, title, seconds, total, net_ready, code);
	return buf;
}

/* The string is whole UTF-8: no cut-off character, no orphaned continuation bytes. */
static int utf8_whole(const char *s)
{
	const unsigned char *p = (const unsigned char *)s;

	while(*p)
	{
		int need = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 :
		           (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
		if(need < 0) return 0;
		p++;
		for(int i = 0; i < need; i++, p++) if((*p & 0xC0) != 0x80) return 0;
	}

	return 1;
}

static const char *trimmed(char *buf, const char *text)
{
	strcpy(buf, text);
	gowithme_utf8_trim(buf, buf + strlen(buf));
	return buf;
}

/* A Japanese, Chinese or Korean character, or a full-width sign: it takes two
 * columns. Unicode's East Asian Width W and F, the ranges our strings use. */
static int wide(uint32_t c)
{
	return (c >= 0x1100 && c <= 0x115F) || (c >= 0x2E80 && c <= 0x303E) ||
	       (c >= 0x3041 && c <= 0x33FF) || (c >= 0x3400 && c <= 0x4DBF) ||
	       (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xA000 && c <= 0xA4CF) ||
	       (c >= 0xAC00 && c <= 0xD7A3) || (c >= 0xF900 && c <= 0xFAFF) ||
	       (c >= 0xFE30 && c <= 0xFE4F) || (c >= 0xFF00 && c <= 0xFF60) ||
	       (c >= 0xFFE0 && c <= 0xFFE6);
}

/* How many columns the longest line of the message takes, starting from line from
 * (0 is the first). The toast breaks a line longer than 28 characters by itself, and not always
 * where we would like; we do not shorten the game title, everything else is ours.
 * How wide the toast is for CJK is not known, so a wide character counts as two:
 * the safe side. */
static int widest_line(const char *msg, int from)
{
	int line = 0, width = 0, widest = 0;
	const unsigned char *p = (const unsigned char *)msg;

	for(;;)
	{
		if(*p == '\n' || !*p)
		{
			if(line >= from && width > widest) widest = width;
			if(!*p) break;
			line++;
			width = 0;
			p++;
			continue;
		}

		int extra = *p < 0x80 ? 0 : *p >= 0xF0 ? 3 : *p >= 0xE0 ? 2 : 1;
		uint32_t c = extra ? *p & (0x3F >> extra) : *p;
		for(p++; extra-- && (*p & 0xC0) == 0x80; p++) c = c << 6 | (*p & 0x3F);
		width += wide(c) ? 2 : 1;
	}

	return widest;
}

static void fits(const char *what, const char *msg, int from)
{
	int width = widest_line(msg, from);

	if(width <= GOWITHME_TOAST_COLS) return;

	printf("  FAIL line wider than the toast (%d > %d): %s, %s\n    %s\n", width, GOWITHME_TOAST_COLS,
	       gowithme_lang_tags[gowithme_lang], what, msg);
	failures++;
}

/* Every message in every language, with the longest numbers and reasons:
 * none of our lines is wider than the toast. The game title and the profile name are short:
 * their length is not ours to control. */
static void all_fit(void)
{
	static const int codes[] = {
		GOWITHME_HTTP_ERR_SOCKET, GOWITHME_HTTP_ERR_RESOLVE, GOWITHME_HTTP_ERR_CONNECT,
		GOWITHME_HTTP_ERR_SEND, GOWITHME_HTTP_ERR_RECV, GOWITHME_HTTP_ERR_PARSE,
		400, 401, 403, 404, 413, 429, 500, 503, 599, 418, -99, 0, 200,
		GOWITHME_MSG_REFUSED,
	};
	/* 9 h 59 min: the longest session entry is shorter than ten hours. */
	static const uint32_t spans[] = { 45, 2820, 3600, 35940 };
	char buf[GOWITHME_MSG_MAX];
	int before = failures;

	for(int lang = 0; lang < GOWITHME_LANG_COUNT; lang++)
	{
		gowithme_lang = lang;

		gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");  fits("startup", buf, 0);
		gowithme_msg_started(buf, sizeof(buf), 0, "");              fits("no token", buf, 0);
		fits("old plugin", gowithme_msg_legacy(), 0);
		fits("autostart", gowithme_msg_autostart(), 0);
		fits("token found", gowithme_msg_token_found(), 0);

		for(size_t c = 0; c < sizeof(codes) / sizeof(codes[0]); c++)
		{
			gowithme_msg_offline(buf, sizeof(buf), codes[c]);   fits("no connection", buf, 0);
			gowithme_msg_trophies(buf, sizeof(buf), codes[c]);  fits("trophies", buf, 0);

			for(size_t d = 0; d < sizeof(spans) / sizeof(spans[0]); d++)
			{
				gowithme_msg_session(buf, sizeof(buf), "Game", spans[d], 4294967295u, 1, codes[c]);
				fits("session", buf, 1);
				gowithme_msg_session(buf, sizeof(buf), "Game", spans[d], 0, 0, codes[c]);
				fits("session without a token", buf, 1);
			}
		}
	}

	if(failures == before)
		printf("  ok   no line is wider than %d columns, %d languages\n", GOWITHME_TOAST_COLS, GOWITHME_LANG_COUNT);
}

int main(void)
{
	char buf[GOWITHME_MSG_MAX];

	gowithme_lang = GOWITHME_LANG_EN;
	printf("English: startup:\n");

	gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");
	check("started", buf, "gowithme.club started\n" GOWITHME_VERSION " \xC2\xB7 SamplePlayer");

	gowithme_msg_started(buf, sizeof(buf), 1, "");
	check("profile not determined", buf, "gowithme.club started\n" GOWITHME_VERSION);

	gowithme_msg_started(buf, sizeof(buf), 0, "SamplePlayer");
	check("no token", buf, "gowithme.club has no token\nAdd gowithme.club.cfg");

	gowithme_msg_offline(buf, sizeof(buf), 401);
	check("first heartbeat: token rejected", buf, "gowithme.club not connected\nToken rejected (401)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_CONNECT);
	check("first heartbeat: no connection", buf, "gowithme.club not connected\nNo connection (-3)");

	gowithme_msg_offline(buf, sizeof(buf), 418);
	check("first heartbeat: code without a name", buf, "gowithme.club not connected\nCode 418");

	check("old plugin in memory", gowithme_msg_legacy(),
	      "gowithme.club isn't running\nDelete the old gwm.sprx,\n"
	      "restart the console\nand load the plugin again");
	check("autostart", gowithme_msg_autostart(), "gowithme.club\nStarts with the console");
	check("token found", gowithme_msg_token_found(), "gowithme.club started\nToken found");

	printf("English: closed session:\n");

	check("recorded",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 200),
	      "Demon's Souls\n47 min recorded");

	check("recorded, with the game total",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 200),
	      "Demon's Souls\n47 min recorded\n12 h total");

	check("first session in the game: same total, not repeated",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 2820, 1, 200),
	      "Demon's Souls\n47 min recorded");

	check("no token",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 0, 0),
	      "Demon's Souls\n47 min not sent\nNo token");

	check("network did not allow sending",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_HTTP_ERR_CONNECT),
	      "Demon's Souls\n47 min, will send later\nNo connection (-3)");

	check("token rejected",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 401),
	      "Demon's Souls\n47 min, will send later\nToken rejected (401)");

	/* 400 and 413 clear the queue (upload.h): the data is gone everywhere,
	 * and "we will send it later" would be a lie here. */
	check("server rejected it: data lost",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 400),
	      "Demon's Souls\n47 min not recorded\nRequest refused (400)");

	check("queue did not drain fully",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 0),
	      "Demon's Souls\n47 min, will send later");

	/* Reply 200, but the server did not take this session (reply.h). */
	check("server replied but did not take the session",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_MSG_REFUSED),
	      "Demon's Souls\n47 min not recorded\nRefused by the server");

	/* The total for the game is shown only for a recorded session. */
	check("total is not shown without a record",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 0),
	      "Demon's Souls\n47 min, will send later");

	printf("English: duration:\n");

	check("under a minute: not 0 min",
	      session(buf, sizeof(buf), "Tekken 6", 45, 0, 1, 200), "Tekken 6\n< 1 min recorded");

	check("exactly a minute",
	      session(buf, sizeof(buf), "Tekken 6", 60, 0, 1, 200), "Tekken 6\n1 min recorded");

	check("hours and minutes",
	      session(buf, sizeof(buf), "Tekken 6", 8220, 0, 1, 200), "Tekken 6\n2 h 17 min recorded");

	check("exactly an hour: no zero minutes",
	      session(buf, sizeof(buf), "Tekken 6", 3600, 0, 1, 200), "Tekken 6\n1 h recorded");

	check("total with minutes",
	      session(buf, sizeof(buf), "Tekken 6", 3600, 45240, 1, 200),
	      "Tekken 6\n1 h recorded\n12 h 34 min total");

	printf("English: trophies:\n");

	gowithme_msg_trophies(buf, sizeof(buf), 200);
	check("set sent", buf, "gowithme.club\nTrophies sent");

	gowithme_msg_trophies(buf, sizeof(buf), GOWITHME_HTTP_ERR_RECV);
	check("server did not reply", buf, "gowithme.club\nTrophies not sent\nNo reply (-5)");

	gowithme_msg_trophies(buf, sizeof(buf), 503);
	check("any 5xx: one word", buf, "gowithme.club\nTrophies not sent\nServer error (503)");

	gowithme_msg_trophies(buf, sizeof(buf), 418);
	check("unknown code is printed as a number", buf, "gowithme.club\nTrophies not sent\nCode 418");

	gowithme_msg_trophies(buf, sizeof(buf), -99);
	check("unknown negative: with its sign", buf, "gowithme.club\nTrophies not sent\nCode -99");

	gowithme_lang = GOWITHME_LANG_RU;
	printf("Russian: startup:\n");

	gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");
	check("started", buf, "gowithme.club запущен\n" GOWITHME_VERSION " · SamplePlayer");

	gowithme_msg_started(buf, sizeof(buf), 0, "");
	check("no token", buf, "gowithme.club без токена\nНужен gowithme.club.cfg");

	gowithme_msg_offline(buf, sizeof(buf), 401);
	check("first heartbeat: token rejected", buf, "gowithme.club не подключён\nТокен не принят (401)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_CONNECT);
	check("first heartbeat: no connection", buf, "gowithme.club не подключён\nНет связи (-3)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_RESOLVE);
	check("first heartbeat: server not found", buf, "gowithme.club не подключён\nСервер не найден (-2)");

	gowithme_msg_offline(buf, sizeof(buf), 418);
	check("first heartbeat: code without a name", buf, "gowithme.club не подключён\nКод 418");

	check("old plugin in memory", gowithme_msg_legacy(),
	      "gowithme.club не запущен\nУдалите старый gwm.sprx,\n"
	      "перезагрузите консоль\nи загрузите плагин снова");
	check("autostart", gowithme_msg_autostart(), "gowithme.club\nЗапускается с консолью");
	check("token found", gowithme_msg_token_found(), "gowithme.club запущен\nТокен найден");

	printf("Russian: closed session:\n");

	check("recorded",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 200),
	      "Demon's Souls\nЗаписано 47 мин");

	check("recorded, with the game total",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 200),
	      "Demon's Souls\nЗаписано 47 мин\nВсего 12 ч");

	check("no token",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 0, 0),
	      "Demon's Souls\n47 мин не отправлено\nНет токена");

	check("network did not allow sending",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_HTTP_ERR_CONNECT),
	      "Demon's Souls\n47 мин, отправим позже\nНет связи (-3)");

	check("server rejected it: data lost",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 413),
	      "Demon's Souls\n47 мин не записано\nЗапрос слишком велик (413)");

	check("queue did not drain fully",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 0),
	      "Demon's Souls\n47 мин, отправим позже");

	check("server replied but did not take the session",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_MSG_REFUSED),
	      "Demon's Souls\n47 мин не записано\nСервер не принял сессию");

	check("under a minute",
	      session(buf, sizeof(buf), "Tekken 6", 45, 0, 1, 200), "Tekken 6\nЗаписано < 1 мин");

	check("hours and minutes, total with minutes",
	      session(buf, sizeof(buf), "Tekken 6", 8220, 45240, 1, 200),
	      "Tekken 6\nЗаписано 2 ч 17 мин\nВсего 12 ч 34 мин");

	printf("Russian: trophies:\n");

	gowithme_msg_trophies(buf, sizeof(buf), 200);
	check("set sent", buf, "gowithme.club\nТрофеи отправлены");

	gowithme_msg_trophies(buf, sizeof(buf), 429);
	check("refusal with a reason", buf, "gowithme.club\nТрофеи не отправлены\nСлишком часто (429)");

	gowithme_msg_trophies(buf, sizeof(buf), -99);
	check("code without a name", buf, "gowithme.club\nТрофеи не отправлены\nКод -99");

	printf("line width:\n");

	all_fit();
	gowithme_lang = GOWITHME_LANG_RU;

	printf("game title:\n");

	/* PARAM.SFO holds a real line break: the layout of the
	 * message is ours to decide, not PARAM.SFO's editor. */
	check("line break from PARAM.SFO does not add an extra line",
	      session(buf, sizeof(buf),
	              "Uncharted 3: Drake's Deception\nGame of the Year", 2820, 0, 1, 200),
	      "Uncharted 3: Drake's Deception Game of the Year\n"
	      "Записано 47 мин");

	check("title not determined: at least the title id",
	      session(buf, sizeof(buf), "BLES00932", 2820, 0, 1, 200),
	      "BLES00932\nЗаписано 47 мин");

	printf("trimming by character:\n");

	{
		char cut[32];

		check("whole Cyrillic is left alone", trimmed(cut, "Игра"), "Игра");
		check("half of a two-byte character is removed", trimmed(cut, "Игр\xD0"), "Игр");
		check("two thirds of a three-byte character are removed", trimmed(cut, "ab\xE3\x81"), "ab");
		check("a third of a three-byte character is removed", trimmed(cut, "ab\xE3"), "ab");
		check("a whole three-byte character is left alone", trimmed(cut, "ab\xE3\x81\x82"), "ab\xE3\x81\x82");
		check("Latin is left alone", trimmed(cut, "Tekken 6"), "Tekken 6");
		check("an orphaned continuation byte is removed", trimmed(cut, "ab\x81"), "ab");
		check("empty string", trimmed(cut, ""), "");
	}

	printf("buffer limits:\n");

	{
		/* A Cyrillic title and a buffer of any length: the string must
		 * be cut at the buffer, not run past it and not end in the middle of a
		 * character, at any length. */
		enum { GUARD = 16 };
		char small[GOWITHME_MSG_MAX + GUARD];
		int ok = 1;

		for(int lang = 0; lang < GOWITHME_LANG_COUNT && ok; lang++)
		for(size_t limit = 8; limit <= GOWITHME_MSG_MAX && ok; limit++)
		{
			gowithme_lang = lang;
			memset(small, 0x7F, sizeof(small));

			size_t n = gowithme_msg_session(small, limit, "Ведьмак 3: Дикая Охота",
			                                359999, 0, 1, GOWITHME_HTTP_ERR_RESOLVE);

			for(size_t i = limit; i < limit + GUARD; i++) if(small[i] != 0x7F) ok = 0;
			if(n >= limit || small[n] != 0 || !utf8_whole(small)) ok = 0;

			if(!ok) printf("  FAIL %s, buffer %zu: n=%zu «%s»\n", gowithme_lang_tags[lang], limit, n, small);
		}

		if(ok) printf("  ok   any buffer size, every language: no overrun and no half a character\n");
		else failures++;
	}

	{
		/* The longest real message must fit into GOWITHME_MSG_MAX
		 * whole: a cut-off tail is a lost reason. A title of
		 * 63 bytes, the longest durations and every reason, in every language. */
		static const int codes[] = {
			GOWITHME_HTTP_ERR_SOCKET, GOWITHME_HTTP_ERR_RESOLVE, GOWITHME_HTTP_ERR_CONNECT,
			GOWITHME_HTTP_ERR_SEND, GOWITHME_HTTP_ERR_RECV, GOWITHME_HTTP_ERR_PARSE,
			400, 401, 403, 404, 413, 429, 500, 418, -99, 0, 200, GOWITHME_MSG_REFUSED,
		};
		char title[TITLE_MAX], reason[GOWITHME_MSG_MAX];
		size_t longest = 0;
		int ok = 1;

		memset(title, 'W', sizeof(title) - 1);
		title[sizeof(title) - 1] = 0;

		for(int lang = 0; lang < GOWITHME_LANG_COUNT; lang++)
		{
			gowithme_lang = lang;

			for(size_t c = 0; c < sizeof(codes) / sizeof(codes[0]); c++)
			{
				size_t n = gowithme_msg_session(buf, sizeof(buf), title, 35940, 4294967295u, 1, codes[c]);
				if(n > longest) longest = n;

				gowithme_code_text(reason, reason + sizeof(reason), codes[c]);
				int has_reason = codes[c] == 0 || codes[c] == 200 || codes[c] == GOWITHME_MSG_REFUSED ||
				                 strstr(buf, reason) != NULL;

				if(n >= sizeof(buf) - 1 || !has_reason)
				{
					printf("  FAIL %s, code %d: tail cut off: %s\n", gowithme_lang_tags[lang], codes[c], buf);
					ok = 0;
				}

				n = gowithme_msg_session(buf, sizeof(buf), title, 35940, 0, 0, codes[c]);
				if(n > longest) longest = n;
				n = gowithme_msg_trophies(buf, sizeof(buf), codes[c]);
				if(n > longest) longest = n;
				n = gowithme_msg_offline(buf, sizeof(buf), codes[c]);
				if(n > longest) longest = n;
			}
		}

		if(ok && longest < sizeof(buf) - 1)
			printf("  ok   a long title does not eat the reason (longest %zu of %d)\n", longest, GOWITHME_MSG_MAX);
		else failures++;
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
