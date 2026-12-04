/* Хостовый тест текстов уведомлений XMB.
 *
 * Сообщение видит человек у телевизора, а проверить его на консоли стоит
 * перезагрузки — поэтому формат ловится здесь, до сборки плагина. Оба языка:
 * русский на русской консоли, английский на остальных.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "msg.h"

/* GOWITHME_TITLE_LEN из game.h. Сам game.h сюда не включить — он тянет vsh,
 * а ради одной константы городить заглушки незачем. */
#define TITLE_MAX 64

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    получено: %s\n    ожидалось: %s\n", what, got, want);
	failures++;
}

static const char *session(char *buf, size_t size, const char *title,
                           uint32_t seconds, uint32_t total, int net_ready, int code)
{
	gowithme_msg_session(buf, size, title, seconds, total, net_ready, code);
	return buf;
}

/* Строка — целый UTF-8: ни оборванного символа, ни ничьих продолжений. */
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

static const char *capped(char *buf, const char *text)
{
	strcpy(buf, text);
	gowithme_cap_first(buf);
	return buf;
}

/* Сколько символов в самой длинной строке сообщения, начиная со строки from
 * (0 — первая). Тост ломает строку длиннее 28 символов сам, и не всегда там,
 * где хотелось бы; название игры мы не укорачиваем, всё остальное — наше. */
static int widest_line(const char *msg, int from)
{
	int line = 0, width = 0, widest = 0;

	for(const unsigned char *p = (const unsigned char *)msg; ; p++)
	{
		if(*p == '\n' || !*p)
		{
			if(line >= from && width > widest) widest = width;
			if(!*p) break;
			line++;
			width = 0;
		}
		else if((*p & 0xC0) != 0x80) width++; /* начало символа */
	}

	return widest;
}

static void fits(const char *what, const char *msg, int from)
{
	int width = widest_line(msg, from);

	if(width <= GOWITHME_TOAST_COLS) return;

	printf("  FAIL строка шире тоста (%d > %d): %s\n    %s\n", width, GOWITHME_TOAST_COLS, what, msg);
	failures++;
}

/* Каждое сообщение на обоих языках, с самыми длинными числами и причинами:
 * ни одна наша строка не шире тоста. Название игры и имя профиля короткие —
 * их длиной распоряжаемся не мы. */
static void all_fit(void)
{
	static const int codes[] = {
		GOWITHME_HTTP_ERR_SOCKET, GOWITHME_HTTP_ERR_RESOLVE, GOWITHME_HTTP_ERR_CONNECT,
		GOWITHME_HTTP_ERR_SEND, GOWITHME_HTTP_ERR_RECV, GOWITHME_HTTP_ERR_PARSE,
		400, 401, 403, 404, 413, 429, 500, 503, 599, 418, -99, 0, 200,
		GOWITHME_MSG_REFUSED,
	};
	/* 9 ч 59 мин — самая длинная запись сессии короче десяти часов. */
	static const uint32_t spans[] = { 45, 2820, 3600, 35940 };
	char buf[GOWITHME_MSG_MAX];
	int before = failures;

	for(int lang = GOWITHME_LANG_EN; lang <= GOWITHME_LANG_RU; lang++)
	{
		gowithme_lang = lang;

		gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");  fits("запуск", buf, 0);
		gowithme_msg_started(buf, sizeof(buf), 0, "");              fits("без токена", buf, 0);
		fits("старый плагин", gowithme_msg_legacy(), 0);
		fits("автозагрузка", gowithme_msg_autostart(), 0);
		fits("токен появился", gowithme_msg_token_found(), 0);

		for(size_t c = 0; c < sizeof(codes) / sizeof(codes[0]); c++)
		{
			gowithme_msg_offline(buf, sizeof(buf), codes[c]);   fits("нет подключения", buf, 0);
			gowithme_msg_trophies(buf, sizeof(buf), codes[c]);  fits("трофеи", buf, 0);

			for(size_t d = 0; d < sizeof(spans) / sizeof(spans[0]); d++)
			{
				gowithme_msg_session(buf, sizeof(buf), "Game", spans[d], 4294967295u, 1, codes[c]);
				fits("сессия", buf, 1);
				gowithme_msg_session(buf, sizeof(buf), "Game", spans[d], 0, 0, codes[c]);
				fits("сессия без токена", buf, 1);
			}
		}
	}

	if(failures == before) printf("  ok   ни одна строка не шире %d символов, оба языка\n", GOWITHME_TOAST_COLS);
}

int main(void)
{
	char buf[GOWITHME_MSG_MAX];

	printf("язык:\n");

	if(gowithme_lang_of(GOWITHME_SYSTEM_LANG_RU) == GOWITHME_LANG_RU &&
	   gowithme_lang_of(1) == GOWITHME_LANG_EN && gowithme_lang_of(-1) == GOWITHME_LANG_EN &&
	   gowithme_lang_of(0) == GOWITHME_LANG_EN)
		printf("  ok   русский — только на русской консоли\n");
	else { printf("  FAIL выбор языка\n"); failures++; }

	gowithme_lang = GOWITHME_LANG_EN;
	printf("английский — загрузка:\n");

	gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");
	check("запущен", buf, "gowithme.club started\n" GOWITHME_VERSION " \xC2\xB7 SamplePlayer");

	gowithme_msg_started(buf, sizeof(buf), 1, "");
	check("профиль не определился", buf, "gowithme.club started\n" GOWITHME_VERSION);

	gowithme_msg_started(buf, sizeof(buf), 0, "SamplePlayer");
	check("без токена", buf, "gowithme.club has no token\nAdd gowithme.club.cfg");

	gowithme_msg_offline(buf, sizeof(buf), 401);
	check("первый heartbeat: токен не принят", buf, "gowithme.club not connected\nToken rejected (401)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_CONNECT);
	check("первый heartbeat: нет связи", buf, "gowithme.club not connected\nNo connection (-3)");

	gowithme_msg_offline(buf, sizeof(buf), 418);
	check("первый heartbeat: код без названия", buf, "gowithme.club not connected\nCode 418");

	check("старый плагин в памяти", gowithme_msg_legacy(),
	      "gowithme.club isn't running\nDelete the old gwm.sprx,\n"
	      "restart the console\nand load the plugin again");
	check("автозагрузка", gowithme_msg_autostart(), "gowithme.club\nStarts with the console");
	check("токен появился", gowithme_msg_token_found(), "gowithme.club started\nToken found");

	printf("английский — закрытая сессия:\n");

	check("записана",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 200),
	      "Demon's Souls\n47 min recorded");

	check("записана, с итогом за игру",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 200),
	      "Demon's Souls\n47 min recorded\n12 h total");

	check("первая сессия в игре — итог тот же, не повторяем",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 2820, 1, 200),
	      "Demon's Souls\n47 min recorded");

	check("без токена",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 0, 0),
	      "Demon's Souls\n47 min not sent\nNo token");

	check("сеть не дала отправить",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_HTTP_ERR_CONNECT),
	      "Demon's Souls\n47 min, will send later\nNo connection (-3)");

	check("токен не принят",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 401),
	      "Demon's Souls\n47 min, will send later\nToken rejected (401)");

	/* 400 и 413 очищают очередь (upload.h) — данных больше нет нигде,
	 * и «отправим позже» тут было бы враньём. */
	check("сервер не принял — данные потеряны",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 400),
	      "Demon's Souls\n47 min not recorded\nRequest refused (400)");

	check("очередь не разошлась целиком",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 0),
	      "Demon's Souls\n47 min, will send later");

	/* Ответ 200, но эту сессию сервер не взял (reply.h). */
	check("сервер ответил, но сессию не взял",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_MSG_REFUSED),
	      "Demon's Souls\n47 min not recorded\nRefused by the server");

	/* Итог за игру показываем только у записанной сессии. */
	check("итог без записи не показывается",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 0),
	      "Demon's Souls\n47 min, will send later");

	printf("английский — длительность:\n");

	check("меньше минуты — не «0 min»",
	      session(buf, sizeof(buf), "Tekken 6", 45, 0, 1, 200), "Tekken 6\n< 1 min recorded");

	check("ровно минута",
	      session(buf, sizeof(buf), "Tekken 6", 60, 0, 1, 200), "Tekken 6\n1 min recorded");

	check("часы и минуты",
	      session(buf, sizeof(buf), "Tekken 6", 8220, 0, 1, 200), "Tekken 6\n2 h 17 min recorded");

	check("ровно час — без нулевых минут",
	      session(buf, sizeof(buf), "Tekken 6", 3600, 0, 1, 200), "Tekken 6\n1 h recorded");

	check("итог с минутами",
	      session(buf, sizeof(buf), "Tekken 6", 3600, 45240, 1, 200),
	      "Tekken 6\n1 h recorded\n12 h 34 min total");

	printf("английский — трофеи:\n");

	gowithme_msg_trophies(buf, sizeof(buf), 200);
	check("набор уехал", buf, "gowithme.club\nTrophies sent");

	gowithme_msg_trophies(buf, sizeof(buf), GOWITHME_HTTP_ERR_RECV);
	check("сервер не ответил", buf, "gowithme.club\nTrophies not sent\nNo reply (-5)");

	gowithme_msg_trophies(buf, sizeof(buf), 503);
	check("любой 5xx — одним словом", buf, "gowithme.club\nTrophies not sent\nServer error (503)");

	gowithme_msg_trophies(buf, sizeof(buf), 418);
	check("неизвестный код печатается числом", buf, "gowithme.club\nTrophies not sent\nCode 418");

	gowithme_msg_trophies(buf, sizeof(buf), -99);
	check("неизвестный отрицательный — со знаком", buf, "gowithme.club\nTrophies not sent\nCode -99");

	gowithme_lang = GOWITHME_LANG_RU;
	printf("русский — загрузка:\n");

	gowithme_msg_started(buf, sizeof(buf), 1, "SamplePlayer");
	check("запущен", buf, "gowithme.club запущен\n" GOWITHME_VERSION " · SamplePlayer");

	gowithme_msg_started(buf, sizeof(buf), 0, "");
	check("без токена", buf, "gowithme.club без токена\nНужен gowithme.club.cfg");

	gowithme_msg_offline(buf, sizeof(buf), 401);
	check("первый heartbeat: токен не принят", buf, "gowithme.club не подключён\nТокен не принят (401)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_CONNECT);
	check("первый heartbeat: нет связи", buf, "gowithme.club не подключён\nНет связи (-3)");

	gowithme_msg_offline(buf, sizeof(buf), GOWITHME_HTTP_ERR_RESOLVE);
	check("первый heartbeat: сервер не найден", buf, "gowithme.club не подключён\nСервер не найден (-2)");

	gowithme_msg_offline(buf, sizeof(buf), 418);
	check("первый heartbeat: код без названия", buf, "gowithme.club не подключён\nКод 418");

	check("старый плагин в памяти", gowithme_msg_legacy(),
	      "gowithme.club не запущен\nУдалите старый gwm.sprx,\n"
	      "перезагрузите консоль\nи загрузите плагин снова");
	check("автозагрузка", gowithme_msg_autostart(), "gowithme.club\nЗапускается с консолью");
	check("токен появился", gowithme_msg_token_found(), "gowithme.club запущен\nТокен найден");

	printf("русский — закрытая сессия:\n");

	check("записана",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 200),
	      "Demon's Souls\nЗаписано 47 мин");

	check("записана, с итогом за игру",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 43200, 1, 200),
	      "Demon's Souls\nЗаписано 47 мин\nВсего 12 ч");

	check("без токена",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 0, 0),
	      "Demon's Souls\n47 мин не отправлено\nНет токена");

	check("сеть не дала отправить",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_HTTP_ERR_CONNECT),
	      "Demon's Souls\n47 мин, отправим позже\nНет связи (-3)");

	check("сервер не принял — данные потеряны",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 413),
	      "Demon's Souls\n47 мин не записано\nЗапрос слишком велик (413)");

	check("очередь не разошлась целиком",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, 0),
	      "Demon's Souls\n47 мин, отправим позже");

	check("сервер ответил, но сессию не взял",
	      session(buf, sizeof(buf), "Demon's Souls", 2820, 0, 1, GOWITHME_MSG_REFUSED),
	      "Demon's Souls\n47 мин не записано\nСервер не принял сессию");

	check("меньше минуты",
	      session(buf, sizeof(buf), "Tekken 6", 45, 0, 1, 200), "Tekken 6\nЗаписано < 1 мин");

	check("часы и минуты, итог с минутами",
	      session(buf, sizeof(buf), "Tekken 6", 8220, 45240, 1, 200),
	      "Tekken 6\nЗаписано 2 ч 17 мин\nВсего 12 ч 34 мин");

	printf("русский — трофеи:\n");

	gowithme_msg_trophies(buf, sizeof(buf), 200);
	check("набор уехал", buf, "gowithme.club\nТрофеи отправлены");

	gowithme_msg_trophies(buf, sizeof(buf), 429);
	check("отказ с причиной", buf, "gowithme.club\nТрофеи не отправлены\nСлишком часто (429)");

	gowithme_msg_trophies(buf, sizeof(buf), -99);
	check("код без названия", buf, "gowithme.club\nТрофеи не отправлены\nКод -99");

	printf("ширина строк:\n");

	all_fit();
	gowithme_lang = GOWITHME_LANG_RU;

	printf("название игры:\n");

	/* В PARAM.SFO живёт настоящий перенос строки — своей раскладкой
	 * сообщения распоряжаемся мы, а не редактор PARAM.SFO. */
	check("перенос из PARAM.SFO не растит лишнюю строку",
	      session(buf, sizeof(buf),
	              "Uncharted 3: Drake's Deception\nGame of the Year", 2820, 0, 1, 200),
	      "Uncharted 3: Drake's Deception Game of the Year\n"
	      "Записано 47 мин");

	check("название не определилось — хотя бы title id",
	      session(buf, sizeof(buf), "BLES00932", 2820, 0, 1, 200),
	      "BLES00932\nЗаписано 47 мин");

	printf("первая буква причины:\n");

	{
		char word[32];

		check("латиница", capped(word, "token rejected"), "Token rejected");
		check("кириллица, первая половина алфавита", capped(word, "нет связи"), "Нет связи");
		check("кириллица, вторая половина алфавита", capped(word, "сервер не найден"), "Сервер не найден");
		check("ё", capped(word, "ёж"), "Ёж");
		check("цифра остаётся", capped(word, "401"), "401");
		check("пустая строка", capped(word, ""), "");
	}

	printf("обрезка по символу:\n");

	{
		char cut[32];

		check("целая кириллица не трогается", trimmed(cut, "Игра"), "Игра");
		check("половина двухбайтового символа убирается", trimmed(cut, "Игр\xD0"), "Игр");
		check("две трети трёхбайтового убираются", trimmed(cut, "ab\xE3\x81"), "ab");
		check("треть трёхбайтового убирается", trimmed(cut, "ab\xE3"), "ab");
		check("целый трёхбайтовый не трогается", trimmed(cut, "ab\xE3\x81\x82"), "ab\xE3\x81\x82");
		check("латиница не трогается", trimmed(cut, "Tekken 6"), "Tekken 6");
		check("ничьё продолжение убирается", trimmed(cut, "ab\x81"), "ab");
		check("пустая строка", trimmed(cut, ""), "");
	}

	printf("границы буфера:\n");

	{
		/* Название из кириллицы и буфер любой длины: строка обязана
		 * обрезаться по буферу, не залезть за него и не кончиться половиной
		 * символа — на любой из длин. */
		enum { GUARD = 16 };
		char small[GOWITHME_MSG_MAX + GUARD];
		int ok = 1;

		for(size_t limit = 8; limit <= GOWITHME_MSG_MAX && ok; limit++)
		{
			memset(small, 0x7F, sizeof(small));

			size_t n = gowithme_msg_session(small, limit, "Ведьмак 3: Дикая Охота",
			                                359999, 0, 1, GOWITHME_HTTP_ERR_RESOLVE);

			for(size_t i = limit; i < limit + GUARD; i++) if(small[i] != 0x7F) ok = 0;
			if(n >= limit || small[n] != 0 || !utf8_whole(small)) ok = 0;

			if(!ok) printf("  FAIL буфер %zu: n=%zu «%s»\n", limit, n, small);
		}

		if(ok) printf("  ok   любой размер буфера: без выхода за край и без половины символа\n");
		else failures++;
	}

	{
		/* Самое длинное реальное сообщение обязано влезать в GOWITHME_MSG_MAX
		 * целиком: обрезанный хвост — это потерянная причина. Название из
		 * 63 байт и самая длинная русская причина. */
		char title[TITLE_MAX];

		memset(title, 'W', sizeof(title) - 1);
		title[sizeof(title) - 1] = 0;

		size_t n = gowithme_msg_session(buf, sizeof(buf), title, 4294967295u, 0, 1, 429);

		if(n < sizeof(buf) - 1 && strstr(buf, "Слишком часто (429)"))
			printf("  ok   длинное название не съедает причину (%zu из %d)\n",
			       n, GOWITHME_MSG_MAX);
		else { printf("  FAIL хвост обрезан: %s\n", buf); failures++; }
	}

	if(failures) { printf("провалено: %d\n", failures); return 1; }
	printf("все проверки прошли\n");
	return 0;
}
