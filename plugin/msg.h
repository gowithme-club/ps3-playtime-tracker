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
 * Language: the console's system language, English where we have no
 * translation (lang.h). The words are in messages.h, one line per language,
 * shared with the PS5 and Switch clients: "Записано 47 мин", "Всего 12 ч".
 * A message is built from them here, so word order is the translation's:
 * "%s recorded" and "Записано %s".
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
#include "messages.h"
#include "version.h"

/* The longest message: a game title (63 bytes) and the tail about delivery with
 * a reason, where a Cyrillic letter takes two bytes and a Japanese one three:
 * under 200 bytes in every language, which tests/msg_test.c checks. */
#define GOWITHME_MSG_MAX 256

/* How many characters per line the toast shows without wrapping it itself. Measured 28;
 * we stay one character shorter. */
#define GOWITHME_TOAST_COLS 27

/* In place of a response code in gowithme_msg_session: the server answered 200, but did not take
 * this session. Not an HTTP code and not a transport code (those are -1..-6). */
#define GOWITHME_MSG_REFUSED (-100)

/* " · " is a middle dot (U+00B7) with spaces. */
#define GOWITHME_DOT " \xC2\xB7 "

/* A duration in words: "1193046 h 28 min" is the longest. */
#define GOWITHME_DUR_MAX 48

/* A line in the console's language, English where the translation has none. */
static const char *gowithme_tr(int id)
{
	const char *s = gowithme_strings[id][gowithme_lang];
	return s ? s : gowithme_strings[id][GOWITHME_LANG_EN];
}

#define GOWITHME_TR(id) gowithme_tr(GOWITHME_S_##id)

/* A template with up to two %s, filled in order: "%s h %s min". There is no
 * snprintf in vsh. */
static char *gowithme_fmt(char *p, const char *end, const char *tmpl, const char *a, const char *b)
{
	while(*tmpl && p < end - 1)
	{
		if(tmpl[0] == '%' && tmpl[1] == 's')
		{
			if(a) p = gowithme_lit(p, end, a);
			a = b;
			b = NULL;
			tmpl += 2;
			continue;
		}

		*p++ = *tmpl++;
	}
	*p = 0;

	return p;
}

/* The reason as a word, as it starts a line. NULL means there is no name, we print the code as is.
 *
 * The negative codes are our own and fill the whole range -1..-6
 * (http.h), so they can be turned into words with no remainder. Of the positive ones
 * we name those where the number explains nothing by itself: 401 is the most
 * common real refusal. */
static const char *gowithme_code_word(int code)
{
	switch(code)
	{
		case GOWITHME_HTTP_ERR_SOCKET:  return GOWITHME_TR(ERR_SOCKET);
		case GOWITHME_HTTP_ERR_RESOLVE: return GOWITHME_TR(ERR_RESOLVE);
		case GOWITHME_HTTP_ERR_CONNECT: return GOWITHME_TR(ERR_CONNECT);
		case GOWITHME_HTTP_ERR_SEND:    return GOWITHME_TR(ERR_SEND);
		case GOWITHME_HTTP_ERR_RECV:    return GOWITHME_TR(ERR_RECV);
		case GOWITHME_HTTP_ERR_PARSE:   return GOWITHME_TR(ERR_PARSE);

		case 400: return GOWITHME_TR(HTTP_400);
		case 401: return GOWITHME_TR(HTTP_401);
		case 403: return GOWITHME_TR(HTTP_403);
		case 404: return GOWITHME_TR(HTTP_404);
		case 413: return GOWITHME_TR(HTTP_413);
		case 429: return GOWITHME_TR(HTTP_429);
	}

	if(code >= 500 && code <= 599) return GOWITHME_TR(HTTP_5XX);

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

/* "Токен не принят (401)", "Нет связи (-3)" or "Код 418" if there is no word. */
static char *gowithme_code_text(char *p, const char *end, int code)
{
	const char *word = gowithme_code_word(code);
	char number[16];

	gowithme_code_number(number, number + sizeof(number), code);

	if(!word) return gowithme_fmt(p, end, GOWITHME_TR(CODE), number, NULL);

	p = gowithme_lit(p, end, word);
	p = gowithme_lit(p, end, " (");
	p = gowithme_lit(p, end, number);

	return gowithme_lit(p, end, ")");
}

/* A duration in words, as in the PS5 client: "< 1 мин", "47 мин", "2 ч 17 мин".
 * A round hour has no zero minutes: "12 ч". Less than a minute is not rounded to zero:
 * "0 мин" reads like a lost session. */
static char *gowithme_dur_text(char *p, const char *end, uint32_t seconds)
{
	if(seconds < 60) return gowithme_lit(p, end, GOWITHME_TR(SPAN_LT1));

	uint32_t minutes = seconds / 60;
	char h[12], m[12];

	gowithme_u64(h, h + sizeof(h), minutes / 60);
	gowithme_u64(m, m + sizeof(m), minutes % 60);

	if(minutes < 60) return gowithme_fmt(p, end, GOWITHME_TR(SPAN_MIN), m, NULL);
	if(minutes % 60 == 0) return gowithme_fmt(p, end, GOWITHME_TR(SPAN_H), h, NULL);

	return gowithme_fmt(p, end, GOWITHME_TR(SPAN_HMIN), h, m);
}

/* A message line around a duration: "%s recorded", "Записано %s". */
static char *gowithme_dur_line(char *p, const char *end, const char *tmpl, uint32_t seconds)
{
	char dur[GOWITHME_DUR_MAX];

	gowithme_dur_text(dur, dur + sizeof(dur), seconds);

	return gowithme_fmt(p, end, tmpl, dur, NULL);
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

/* The reason on a separate line. */
static char *gowithme_reason_line(char *p, const char *end, int code)
{
	p = gowithme_lit(p, end, "\n");

	return gowithme_code_text(p, end, code);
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
		p = gowithme_lit(p, end, GOWITHME_TR(NO_TOKEN));
		return gowithme_msg_done(out, p);
	}

	p = gowithme_lit(p, end, GOWITHME_TR(STARTED));
	p = gowithme_lit(p, end, "\n");
	p = gowithme_lit(p, end, GOWITHME_VERSION);

	if(account[0])
	{
		p = gowithme_lit(p, end, GOWITHME_DOT);
		p = gowithme_title_text(p, end, account);
	}

	return gowithme_msg_done(out, p);
}

/* The first heartbeat after loading did not go through. We do not show success separately:
 * "started" already said it. */
static size_t gowithme_msg_offline(char *out, size_t out_size, int code)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, GOWITHME_TR(OFFLINE));
	p = gowithme_reason_line(p, end, code);

	return gowithme_msg_done(out, p);
}

/* The old plugin is still in memory (migrate.h, gowithme_legacy_loaded). After
 * deletion and a reboot nobody loads by itself: the old line in
 * autoexec.bat leads nowhere, so the fourth line is mandatory. */
static const char *gowithme_msg_legacy(void)
{
	return GOWITHME_TR(LEGACY);
}

/* The plugin registered itself in the autostart. */
static const char *gowithme_msg_autostart(void)
{
	return GOWITHME_TR(AUTOSTART);
}

/* The server no longer knows this console (unlinked.h). */
static const char *gowithme_msg_unlinked(void)
{
	return GOWITHME_TR(UNLINKED);
}

/* The token appeared in the config after the plugin loaded. */
static const char *gowithme_msg_token_found(void)
{
	return GOWITHME_TR(TOKEN_FOUND);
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

	p = gowithme_title_text(p, end, title);
	p = gowithme_lit(p, end, "\n");

	if(net_ready && code == 200)
	{
		p = gowithme_dur_line(p, end, GOWITHME_TR(RECORDED), seconds);

		if(total_seconds > seconds)
		{
			p = gowithme_lit(p, end, "\n");
			p = gowithme_dur_line(p, end, GOWITHME_TR(TOTAL), total_seconds);
		}

		return gowithme_msg_done(out, p);
	}

	if(!net_ready)
		p = gowithme_dur_line(p, end, GOWITHME_TR(NOT_SENT), seconds);
	else if(code == GOWITHME_MSG_REFUSED)
		p = gowithme_dur_line(p, end, GOWITHME_TR(REFUSED), seconds);
	else if(code == 400 || code == 413)
	{
		/* The difference is important: here the data is no longer anywhere, below it lies on
		 * disk and will go again. */
		p = gowithme_dur_line(p, end, GOWITHME_TR(NOT_RECORDED), seconds);
		p = gowithme_reason_line(p, end, code);
	}
	else
	{
		p = gowithme_dur_line(p, end, GOWITHME_TR(SEND_LATER), seconds);
		if(code) p = gowithme_reason_line(p, end, code);
	}

	return gowithme_msg_done(out, p);
}

/* The summary once trophies earned since the last one have reached the site:
 * how many the server saw for the first time. We have no trophy names (TROPUSR.DAT
 * holds only ids), so the count is what there is to say. */
static size_t gowithme_msg_trophies_new(char *out, size_t out_size, uint32_t count)
{
	char n[12];
	char *p = out;
	const char *end = out + out_size;

	gowithme_u64(n, n + sizeof(n), count);
	p = gowithme_fmt(p, end, GOWITHME_TR(TROPHIES_NEW), n, NULL);

	return gowithme_msg_done(out, p);
}

#endif /* GOWITHME_MSG_H */
