/* XMB notification texts.
 *
 * Moved out of main.c into a separate header for one reason: it is the only
 * part of the plugin that a person reads at the TV, and checking it on a
 * console costs a reboot. Here are only string builders, without vsh, so the
 * format is caught by the host test (tests/msg_test.c), and goes to the console
 * already verified.
 *
 * Format: two or three short lines: who is speaking or which game is meant,
 * what happened, how it ended. The system toast wraps text at '\n' and
 * stretches the box to fit the content, but a line longer than 28 characters it breaks
 * itself, at a space, or mid-word if there is none. So the lines are split here,
 * and each one, except the game title, is no longer than GOWITHME_TOAST_COLS: the test
 * guards its length.
 *
 * Language: Russian on a Russian console, English on the others (lang.h).
 * The wording is shared with the PS5 and Switch clients: "Записано 47 мин",
 * "Всего 12 ч".
 *
 * The reason for a refusal is printed as a word and a number together: the word is for a person at the
 * TV, the number is for when they come to support with it.
 */

#ifndef GOWITHME_MSG_H
#define GOWITHME_MSG_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "json.h"
#include "http.h"
#include "lang.h"
#include "version.h"

/* The longest message is the Russian one: a game title (63 bytes) and the tail about
 * delivery with a reason, where a letter takes two bytes: about 190 bytes. */
#define GOWITHME_MSG_MAX 256

/* How many characters per line the toast shows without wrapping it itself. Measured 28;
 * we stay one character shorter. */
#define GOWITHME_TOAST_COLS 27

/* In place of a response code in gowithme_msg_session: the server answered 200, but did not take
 * this session. Not an HTTP code and not a transport code (those are -1..-6). */
#define GOWITHME_MSG_REFUSED (-100)

#define GOWITHME_BRAND "gowithme.club"

/* " · " is a middle dot (U+00B7) with spaces. */
#define GOWITHME_DOT " \xC2\xB7 "

/* The reason as a word. NULL means there is no name, we print the code as is.
 *
 * The negative codes are our own and fill the whole range -1..-6
 * (http.h), so they can be turned into words with no remainder. Of the positive ones
 * we name those where the number explains nothing by itself: 401 is the most
 * common real refusal, 404 usually means the host and port point
 * at someone else's server. */
static const char *gowithme_code_word(int code)
{
	switch(code)
	{
		case GOWITHME_HTTP_ERR_SOCKET:  return GOWITHME_TR("no network", "нет сети");
		case GOWITHME_HTTP_ERR_RESOLVE: return GOWITHME_TR("server not found", "сервер не найден");
		case GOWITHME_HTTP_ERR_CONNECT: return GOWITHME_TR("no connection", "нет связи");
		case GOWITHME_HTTP_ERR_SEND:    return GOWITHME_TR("connection lost", "связь оборвалась");
		case GOWITHME_HTTP_ERR_RECV:    return GOWITHME_TR("no reply", "нет ответа");
		case GOWITHME_HTTP_ERR_PARSE:   return GOWITHME_TR("bad reply", "непонятный ответ");

		case 400: return GOWITHME_TR("request refused", "запрос отклонён");
		case 401: return GOWITHME_TR("token rejected", "токен не принят");
		case 403: return GOWITHME_TR("access denied", "доступ закрыт");
		case 404: return GOWITHME_TR("wrong address", "неверный адрес");
		case 413: return GOWITHME_TR("request too big", "запрос слишком велик");
		case 429: return GOWITHME_TR("too many requests", "слишком часто");
	}

	if(code >= 500 && code <= 599) return GOWITHME_TR("server error", "ошибка сервера");

	return NULL;
}

/* A signed number: the plugin's own codes are negative. */
static char *gowithme_code_number(char *p, const char *end, int code)
{
	if(code < 0)
	{
		p = gowithme_lit(p, end, "-");
		return gowithme_u64(p, end, (uint64_t)(-(int64_t)code));
	}

	return gowithme_u64(p, end, (uint64_t)code);
}

/* "токен не принят (401)", "нет связи (-3)" or "код 418" if there is no word. */
static char *gowithme_code_text(char *p, const char *end, int code)
{
	const char *word = gowithme_code_word(code);

	if(!word)
	{
		p = gowithme_lit(p, end, GOWITHME_TR("code ", "код "));
		return gowithme_code_number(p, end, code);
	}

	p = gowithme_lit(p, end, word);
	p = gowithme_lit(p, end, " (");
	p = gowithme_code_number(p, end, code);

	return gowithme_lit(p, end, ")");
}

/* The first letter capitalized: a reason that starts a line. Latin
 * and Cyrillic in UTF-8: а-п lie in D0 B0..BF, р-я in D1 80..8F, ё is D1 91. */
static void gowithme_cap_first(char *s)
{
	unsigned char a = (unsigned char)s[0];
	unsigned char b = a ? (unsigned char)s[1] : 0;

	if(a >= 'a' && a <= 'z')                   { s[0] = (char)(a - 32); }
	else if(a == 0xD0 && b >= 0xB0 && b <= 0xBF) { s[1] = (char)(b - 0x20); }
	else if(a == 0xD1 && b >= 0x80 && b <= 0x8F) { s[0] = (char)0xD0; s[1] = (char)(b + 0x20); }
	else if(a == 0xD1 && b == 0x91)              { s[0] = (char)0xD0; s[1] = (char)0x81; }
}

/* A duration in words, as in the PS5 client: "< 1 мин", "47 мин", "2 ч 17 мин".
 * A round hour has no zero minutes: "12 ч". Less than a minute is not rounded to zero:
 * "0 мин" reads like a lost session. */
static char *gowithme_dur_text(char *p, const char *end, uint32_t seconds)
{
	const char *min = GOWITHME_TR(" min", " мин");

	if(seconds < 60)
	{
		p = gowithme_lit(p, end, "< 1");
		return gowithme_lit(p, end, min);
	}

	uint32_t minutes = seconds / 60;

	if(minutes >= 60)
	{
		p = gowithme_u64(p, end, minutes / 60);
		p = gowithme_lit(p, end, GOWITHME_TR(" h", " ч"));

		minutes %= 60;
		if(!minutes) return p;

		p = gowithme_lit(p, end, " ");
	}

	p = gowithme_u64(p, end, minutes);

	return gowithme_lit(p, end, min);
}

/* A game title or profile name on one line. PARAM.SFO holds a real
 * line break: the PS3 lays a long name in two lines on the XMB this way
 * ("Uncharted 3: Drake's Deception\nGame of the Year"), and in a toast it
 * would stretch the message to three. We control the layout, not the PARAM.SFO
 * editor. The same reason as for cleaning values in status.h. */
static char *gowithme_title_text(char *p, const char *end, const char *title)
{
	while(*title && p < end - 1)
	{
		unsigned char c = (unsigned char)*title++;
		*p++ = (c < 0x20) ? ' ' : (char)c;
	}
	*p = 0;

	return p;
}

/* End of the build: if the buffer ended in the middle of a character, we drop the half. */
static size_t gowithme_msg_done(char *out, char *p)
{
	return (size_t)(gowithme_utf8_trim(out, p) - out);
}

/* The reason on a separate line, capitalized. */
static char *gowithme_reason_line(char *p, const char *end, int code)
{
	p = gowithme_lit(p, end, "\n");

	char *reason = p;
	p = gowithme_code_text(p, end, code);
	gowithme_cap_first(reason);

	return p;
}

/* The plugin has loaded: the version and whose profile it sees. Without a token, that there is
 * none: then the plugin tracks sessions but sends nothing. */
static size_t gowithme_msg_started(char *out, size_t out_size, int net_ready,
                                   const char *account)
{
	char *p = out;
	const char *end = out + out_size;

	if(!net_ready)
	{
		p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND " has no token\nAdd gowithme.club.cfg",
		                                     GOWITHME_BRAND " без токена\nНужен gowithme.club.cfg"));
		return gowithme_msg_done(out, p);
	}

	p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND " started\n", GOWITHME_BRAND " запущен\n"));
	p = gowithme_lit(p, end, GOWITHME_VERSION);

	if(account[0])
	{
		p = gowithme_lit(p, end, GOWITHME_DOT);
		p = gowithme_title_text(p, end, account);
	}

	return gowithme_msg_done(out, p);
}

/* The first heartbeat after loading did not go through. We do not show success separately:
 * "запущен" already said it. */
static size_t gowithme_msg_offline(char *out, size_t out_size, int code)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND " not connected",
	                                     GOWITHME_BRAND " не подключён"));
	p = gowithme_reason_line(p, end, code);

	return gowithme_msg_done(out, p);
}

/* The old plugin is still in memory (migrate.h, gowithme_legacy_loaded). After
 * deletion and a reboot nobody loads by itself: the old line in
 * autoexec.bat leads nowhere, so the fourth line is mandatory. */
static const char *gowithme_msg_legacy(void)
{
	return GOWITHME_TR(GOWITHME_BRAND " isn't running\n"
	                   "Delete the old gwm.sprx,\n"
	                   "restart the console\n"
	                   "and load the plugin again",
	                   GOWITHME_BRAND " не запущен\n"
	                   "Удалите старый gwm.sprx,\n"
	                   "перезагрузите консоль\n"
	                   "и загрузите плагин снова");
}

/* The plugin registered itself in the autostart. */
static const char *gowithme_msg_autostart(void)
{
	return GOWITHME_TR(GOWITHME_BRAND "\nStarts with the console",
	                   GOWITHME_BRAND "\nЗапускается с консолью");
}

/* The token appeared in the config after the plugin loaded. */
static const char *gowithme_msg_token_found(void)
{
	return GOWITHME_TR(GOWITHME_BRAND " started\nToken found",
	                   GOWITHME_BRAND " запущен\nТокен найден");
}

/* A message about a closed session: the game title, then what became of it.
 * Returns the length.
 *
 * net_ready == 0 means there is no token, nothing was sent at all. Otherwise code: 200 is
 * recorded; 400 and 413: the queue was cleared, but the server did not take the data, and it is no longer
 * anywhere; the rest stayed in the queue and will go later (upload.h). 0 means
 * there was nothing to send or the queue did not drain fully.
 * GOWITHME_MSG_REFUSED: a 200 response, but this very session was rejected by the server
 * (reply.h); such a refusal has no code.
 *
 * total_seconds is how much the person has played this game in all, from the server's
 * response (reply.h); 0 means the server did not say. A value equal to the session itself is not
 * shown: "Записано 47 мин / Всего 47 мин" adds nothing. */
static size_t gowithme_msg_session(char *out, size_t out_size, const char *title,
                                   uint32_t seconds, uint32_t total_seconds,
                                   int net_ready, int code)
{
	char *p = out;
	const char *end = out + out_size;
	const int ru = (gowithme_lang == GOWITHME_LANG_RU);

	p = gowithme_title_text(p, end, title);
	p = gowithme_lit(p, end, "\n");

	if(net_ready && code == 200)
	{
		if(ru) p = gowithme_lit(p, end, "Записано ");
		p = gowithme_dur_text(p, end, seconds);
		if(!ru) p = gowithme_lit(p, end, " recorded");

		if(total_seconds > seconds)
		{
			p = gowithme_lit(p, end, ru ? "\nВсего " : "\n");
			p = gowithme_dur_text(p, end, total_seconds);
			if(!ru) p = gowithme_lit(p, end, " total");
		}

		return gowithme_msg_done(out, p);
	}

	p = gowithme_dur_text(p, end, seconds);

	if(!net_ready)
		p = gowithme_lit(p, end, GOWITHME_TR(" not sent\nNo token", " не отправлено\nНет токена"));
	else if(code == GOWITHME_MSG_REFUSED)
		p = gowithme_lit(p, end, GOWITHME_TR(" not recorded\nRefused by the server",
		                                     " не записано\nСервер не принял сессию"));
	else if(code == 400 || code == 413)
	{
		/* The difference is important: here the data is no longer anywhere, below it lies on
		 * disk and will go again. */
		p = gowithme_lit(p, end, GOWITHME_TR(" not recorded", " не записано"));
		p = gowithme_reason_line(p, end, code);
	}
	else
	{
		p = gowithme_lit(p, end, GOWITHME_TR(", will send later", ", отправим позже"));
		if(code) p = gowithme_reason_line(p, end, code);
	}

	return gowithme_msg_done(out, p);
}

/* A message about sending a trophy set. We have no trophy names:
 * TROPUSR.DAT gives only numeric ids, and a setId like NPWR01234_00 tells a person
 * nothing, so the fact of sending itself is reported. */
static size_t gowithme_msg_trophies(char *out, size_t out_size, int code)
{
	char *p = out;
	const char *end = out + out_size;

	if(code == 200)
		p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND "\nTrophies sent",
		                                     GOWITHME_BRAND "\nТрофеи отправлены"));
	else
	{
		p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND "\nTrophies not sent",
		                                     GOWITHME_BRAND "\nТрофеи не отправлены"));
		p = gowithme_reason_line(p, end, code);
	}

	return gowithme_msg_done(out, p);
}

#endif /* GOWITHME_MSG_H */
