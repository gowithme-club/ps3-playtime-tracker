/* Хостовый тест разбора ответа сервера на отправку сессий.
 *
 * Заголовки — как их отдаёт gowithme.club через Cloudflare: больше килобайта
 * перед телом, тело кусками.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "reply.h"

static int failures = 0;

static void check(const char *what, uint32_t got, uint32_t want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: получено %u, ожидалось %u\n", what, got, want);
	failures++;
}

#define HEAD \
	"HTTP/1.1 200 OK\r\n" \
	"Date: Fri, 04 Dec 2026 08:48:13 GMT\r\n" \
	"Content-Type: application/json; charset=utf-8\r\n" \
	"Transfer-Encoding: chunked\r\n" \
	"Connection: close\r\n" \
	"Cache-Control: no-store\r\n" \
	"content-security-policy: default-src 'self'; script-src 'self' https://static.cloudflareinsights.com; " \
	"style-src 'self' 'unsafe-inline'; img-src 'self' data: https:; media-src 'self'; font-src 'self' data:; " \
	"connect-src 'self' https://cloudflareinsights.com; frame-ancestors 'none'; base-uri 'self'; form-action 'self'\r\n" \
	"permissions-policy: geolocation=(), camera=(), microphone=(), browsing-topics=()\r\n" \
	"referrer-policy: strict-origin-when-cross-origin\r\n" \
	"strict-transport-security: max-age=31536000; includeSubDomains\r\n" \
	"x-content-type-options: nosniff\r\n" \
	"x-frame-options: DENY\r\n" \
	"cf-cache-status: DYNAMIC\r\n" \
	"Report-To: {\"group\":\"cf-nel\",\"max_age\":604800,\"endpoints\":[{\"url\":\"https://a.nel.cloudflare.com/report/v4?s=abc\"}]}\r\n" \
	"Nel: {\"report_to\":\"cf-nel\",\"success_fraction\":0.0,\"max_age\":604800}\r\n" \
	"Server: cloudflare\r\n" \
	"CF-RAY: 0000000000000000-WAW\r\n" \
	"alt-svc: h3=\":443\"; ma=86400\r\n" \
	"\r\n"

#define ROW(total) \
	"{\"titleId\":\"BLES01138\",\"titleName\":\"Demon's Souls\"," \
	"\"startedAt\":\"2026-12-04T08:00:00Z\",\"endedAt\":\"2026-12-04T08:47:00Z\"," \
	"\"seconds\":2820,\"totalSeconds\":" total "}"

static uint32_t total_of(const char *reply)
{
	uint32_t total = 0;

	gowithme_reply_outcome(reply, strlen(reply), &total);
	return total;
}

static uint32_t outcome_of(const char *reply)
{
	uint32_t total = 0;

	return (uint32_t)gowithme_reply_outcome(reply, strlen(reply), &total);
}

int main(void)
{
	printf("итог за игру из ответа сервера:\n");

	check("одна записанная сессия",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":\"2026-12-04T08:47:00Z\",\"sessions\":[" ROW("43200") "]}\r\n0\r\n\r\n"),
	      43200);

	check("сервер не посчитал итог — null",
	      total_of(HEAD "d3\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("null") "]}\r\n0\r\n\r\n"),
	      0);

	check("дубль: ничего не записано",
	      total_of(HEAD "5a\r\n{\"accepted\":0,\"duplicates\":1,\"rejected\":[],"
	               "\"sessionsWatermark\":\"2026-12-04T08:47:00Z\",\"sessions\":[]}\r\n0\r\n\r\n"),
	      0);

	check("две записанные — чей итог, не понять",
	      total_of(HEAD "1a0\r\n{\"accepted\":2,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("43200") "," ROW("900") "]}\r\n0\r\n\r\n"),
	      0);

	/* accepted говорит «одна», а строк две — верим строкам. */
	check("итогов в ответе больше одного",
	      total_of(HEAD "1a0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],"
	               "\"sessionsWatermark\":null,\"sessions\":[" ROW("43200") "," ROW("900") "]}\r\n0\r\n\r\n"),
	      0);

	/* Кавычки в названии экранированы, и имя поля внутри него — не поле. */
	check("имя поля внутри названия игры не считается",
	      total_of(HEAD "f0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"x \\\"totalSeconds\\\":5 y\","
	               "\"seconds\":60,\"totalSeconds\":7200}]}\r\n0\r\n\r\n"),
	      7200);

	/* Граница куска посреди числа: за цифрами не запятая и не скобка. */
	check("число, разорванное границей куска, не берётся",
	      total_of(HEAD "c0\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,"
	               "\"totalSeconds\":43\r\n5\r\n200}]}\r\n0\r\n\r\n"),
	      0);

	check("ответ оборван до итога",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,\"totalSec"),
	      0);

	check("число оборвано концом буфера",
	      total_of(HEAD "d4\r\n{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessionsWatermark\":null,"
	               "\"sessions\":[{\"titleId\":\"BLES00001\",\"titleName\":\"Game\",\"seconds\":60,\"totalSeconds\":43"),
	      0);

	check("без заголовков — не ответ",
	      total_of("{\"accepted\":1,\"sessions\":[" ROW("43200") "]}"), 0);

	check("ошибка сервера",
	      total_of("HTTP/1.1 401 Unauthorized\r\nConnection: close\r\n\r\n"
	               "2b\r\n{\"error\":\"Invalid or missing device token\"}\r\n0\r\n\r\n"),
	      0);

	check("пробел после двоеточия",
	      total_of(HEAD "{\"accepted\": 1,\"sessions\":[{\"seconds\":60,\"totalSeconds\": 3600}]}"),
	      3600);

	check("число больше 32 бит не переполняет",
	      total_of(HEAD "{\"accepted\":1,\"sessions\":[{\"seconds\":60,\"totalSeconds\":99999999999}]}"),
	      0xFFFFFFFFu);

	printf("судьба единственной сессии:\n");

	check("записана",
	      outcome_of(HEAD "{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("43200") "]}"),
	      GOWITHME_REPLY_RECORDED);

	check("записана, итог не посчитан",
	      outcome_of(HEAD "{\"accepted\":1,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("null") "]}"),
	      GOWITHME_REPLY_RECORDED);

	check("дубль — уже была на сервере",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":1,\"rejected\":[],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_DUPLICATE);

	/* Магазин homebrew сервер за игру не считает и отвечает при этом 200. */
	check("отвергнута: не игра",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rejected\":[{\"index\":0,"
	                 "\"reason\":\"non-game title\"}],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_NOT_GAME);

	check("отвергнута по другой причине",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rejected\":[{\"index\":0,"
	                 "\"reason\":\"timestamp in the future\"}],\"sessionsWatermark\":null,\"sessions\":[]}"),
	      GOWITHME_REPLY_REFUSED);

	check("ответ без тела — судим по коду",
	      outcome_of("HTTP/1.1 200 OK\r\nConnection: close\r\n"), GOWITHME_REPLY_UNKNOWN);

	check("ответ оборван до списка отказов — судим по коду",
	      outcome_of(HEAD "{\"accepted\":0,\"duplicates\":0,\"rej"), GOWITHME_REPLY_UNKNOWN);

	check("принято больше одной — судим по коду",
	      outcome_of(HEAD "{\"accepted\":2,\"duplicates\":0,\"rejected\":[],\"sessions\":[" ROW("1") "," ROW("2") "]}"),
	      GOWITHME_REPLY_UNKNOWN);

	if(strlen(HEAD) < 1000) { printf("  FAIL заголовки короче настоящих: %zu\n", strlen(HEAD)); failures++; }

	if(failures) { printf("провалено: %d\n", failures); return 1; }
	printf("все проверки прошли\n");
	return 0;
}
