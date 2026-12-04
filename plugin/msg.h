/* Тексты уведомлений XMB.
 *
 * Вынесено из main.c отдельным заголовком по одной причине: это единственная
 * часть плагина, которую читает человек у телевизора, а проверка её на
 * консоли стоит перезагрузки. Здесь только сборка строк, без vsh, — значит
 * формат ловится хостовым тестом (tests/msg_test.c), а на консоль уезжает
 * уже проверенным.
 *
 * Формат — две-три короткие строки: кто говорит или о какой игре речь,
 * что произошло, чем кончилось. Системный тост переносит текст по '\n' и
 * растягивает коробку под содержимое, но строку длиннее 28 символов ломает
 * сам — по пробелу, а без него посреди слова. Поэтому строки разбиты здесь,
 * и каждая, кроме названия игры, не длиннее GOWITHME_TOAST_COLS: её длину
 * сторожит тест.
 *
 * Язык — русский на русской консоли, английский на остальных (lang.h).
 * Формулировки общие с PS5- и Switch-клиентами: «Записано 47 мин»,
 * «Всего 12 ч».
 *
 * Причина отказа печатается словом и числом сразу: слово нужно человеку у
 * телевизора, число — когда он придёт с этим в поддержку.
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

/* Самое длинное сообщение — русское: название игры (63 байта) и хвост про
 * доставку с причиной, где буква занимает два байта, — около 190 байт. */
#define GOWITHME_MSG_MAX 256

/* Сколько символов в строке тост показывает, не перенося её сам. Замерено 28;
 * держимся на символ короче. */
#define GOWITHME_TOAST_COLS 27

/* Вместо кода ответа в gowithme_msg_session: сервер ответил 200, но эту
 * сессию не взял. Не код HTTP и не код транспорта (те — -1..-6). */
#define GOWITHME_MSG_REFUSED (-100)

#define GOWITHME_BRAND "gowithme.club"

/* « · » — точка посередине (U+00B7) с пробелами. */
#define GOWITHME_DOT " \xC2\xB7 "

/* Причина словом. NULL — названия нет, печатаем код как есть.
 *
 * Отрицательные коды наши собственные и занимают весь диапазон -1..-6
 * (http.h), так что перевести их в слова можно без остатка. Из положительных
 * названы те, где число само по себе ничего не объясняет: 401 — самый
 * частый реальный отказ, 404 обычно значит, что host с портом указывают
 * на чужой сервер. */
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

/* Число со знаком: коды самого плагина отрицательные. */
static char *gowithme_code_number(char *p, const char *end, int code)
{
	if(code < 0)
	{
		p = gowithme_lit(p, end, "-");
		return gowithme_u64(p, end, (uint64_t)(-(int64_t)code));
	}

	return gowithme_u64(p, end, (uint64_t)code);
}

/* «токен не принят (401)», «нет связи (-3)» или «код 418», если слова нет. */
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

/* Первая буква — заглавной: причина, с которой начинается строка. Латиница
 * и кириллица в UTF-8: а–п лежат в D0 B0..BF, р–я — в D1 80..8F, ё — D1 91. */
static void gowithme_cap_first(char *s)
{
	unsigned char a = (unsigned char)s[0];
	unsigned char b = a ? (unsigned char)s[1] : 0;

	if(a >= 'a' && a <= 'z')                   { s[0] = (char)(a - 32); }
	else if(a == 0xD0 && b >= 0xB0 && b <= 0xBF) { s[1] = (char)(b - 0x20); }
	else if(a == 0xD1 && b >= 0x80 && b <= 0x8F) { s[0] = (char)0xD0; s[1] = (char)(b + 0x20); }
	else if(a == 0xD1 && b == 0x91)              { s[0] = (char)0xD0; s[1] = (char)0x81; }
}

/* Длительность словами, как у PS5-клиента: «< 1 мин», «47 мин», «2 ч 17 мин».
 * Ровный час — без нулевых минут: «12 ч». Меньше минуты до нуля не округляем:
 * «0 мин» читается как потерянная сессия. */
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

/* Название игры или имя профиля в одну строку. В PARAM.SFO живёт настоящий
 * перенос строки — PS3 так укладывает длинное имя в две строки на XMB
 * («Uncharted 3: Drake's Deception\nGame of the Year»), — и в тосте он
 * растащил бы сообщение на три. Раскладкой распоряжаемся мы, а не редактор
 * PARAM.SFO. Та же причина, что у чистки значений в status.h. */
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

/* Конец сборки: если буфер кончился посреди символа, половину убираем. */
static size_t gowithme_msg_done(char *out, char *p)
{
	return (size_t)(gowithme_utf8_trim(out, p) - out);
}

/* Причина отдельной строкой, с заглавной буквы. */
static char *gowithme_reason_line(char *p, const char *end, int code)
{
	p = gowithme_lit(p, end, "\n");

	char *reason = p;
	p = gowithme_code_text(p, end, code);
	gowithme_cap_first(reason);

	return p;
}

/* Плагин загрузился: версия и чей профиль он видит. Без токена — что его
 * нет: тогда плагин ведёт сессии, но ничего не отправляет. */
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

/* Первый heartbeat после загрузки не прошёл. Удачу отдельно не показываем:
 * о ней уже сказало «запущен». */
static size_t gowithme_msg_offline(char *out, size_t out_size, int code)
{
	char *p = out;
	const char *end = out + out_size;

	p = gowithme_lit(p, end, GOWITHME_TR(GOWITHME_BRAND " not connected",
	                                     GOWITHME_BRAND " не подключён"));
	p = gowithme_reason_line(p, end, code);

	return gowithme_msg_done(out, p);
}

/* Старый плагин ещё в памяти (migrate.h, gowithme_legacy_loaded). После
 * удаления и перезагрузки сам не загрузится никто — старая строка в
 * autoexec.bat ведёт в никуда, — поэтому четвёртая строка обязательна. */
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

/* Плагин прописался в автозагрузку. */
static const char *gowithme_msg_autostart(void)
{
	return GOWITHME_TR(GOWITHME_BRAND "\nStarts with the console",
	                   GOWITHME_BRAND "\nЗапускается с консолью");
}

/* Токен появился в конфиге уже после загрузки плагина. */
static const char *gowithme_msg_token_found(void)
{
	return GOWITHME_TR(GOWITHME_BRAND " started\nToken found",
	                   GOWITHME_BRAND " запущен\nТокен найден");
}

/* Сообщение о закрытой сессии: название игры, затем что с ней стало.
 * Возвращает длину.
 *
 * net_ready == 0 — токена нет, отправки не было вовсе. Иначе code: 200 —
 * записано; 400 и 413 — очередь очищена, но сервер данные не взял, их больше
 * нет нигде; остальное осталось в очереди и уедет позже (upload.h). 0 —
 * отправлять было нечего или очередь разошлась не вся.
 * GOWITHME_MSG_REFUSED — ответ 200, но именно эту сессию сервер отверг
 * (reply.h); кода у такого отказа нет.
 *
 * total_seconds — сколько человек наиграл в эту игру всего, из ответа
 * сервера (reply.h); 0 — сервер не сказал. Равное самой сессии не
 * показываем: «Записано 47 мин / Всего 47 мин» ничего не добавляет. */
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
		/* Разница важная: здесь данных больше нет нигде, ниже — лежат на
		 * диске и поедут снова. */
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

/* Сообщение об отправке трофейного набора. Названий трофеев у нас нет —
 * TROPUSR.DAT отдаёт только числовые id, а setId вида NPWR01234_00 человеку
 * ничего не говорит, — поэтому сообщается сам факт отправки. */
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
