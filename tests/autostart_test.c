/* Хостовый тест самопрописи в автозагрузку.
 *
 * Плагин переписывает /dev_hdd0/autoexec.bat — файл, который ему не
 * принадлежит: там живут чужие плагины, и ошибка стоит человеку
 * автозагрузки целиком. Поэтому сборка нового содержимого проверяется
 * здесь, а не на консоли.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "autostart.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    получено:  «%s»\n    ожидалось: «%s»\n", what, got, want);
	failures++;
}

static const char *build(char *out, size_t size, const char *existing)
{
	size_t n = gowithme_autostart_build(out, size, existing, strlen(existing));

	out[n] = 0;
	return out;
}

static const char *strip(char *out, const char *existing)
{
	out[gowithme_autostart_strip(out, existing, strlen(existing))] = 0;
	return out;
}

int main(void)
{
	char buf[GOWITHME_AUTOEXEC_MAX];

	printf("файла нет:\n");

	check("пишем полный блок с ожиданием XMB",
	      build(buf, sizeof(buf), ""),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	printf("файл с чужими плагинами:\n");

	check("дописываемся в конец, чужое на месте",
	      build(buf, sizeof(buf),
	            "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("нет последнего перевода строки — добавляем свой",
	      build(buf, sizeof(buf),
	            "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx"),
	      "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	/* Без ожидания XMB команда может выполниться раньше, чем система готова,
	 * а ранняя загрузка плагина роняет консоль. */
	check("в чужом файле нет wait xmb — добавляем своё ожидание",
	      build(buf, sizeof(buf), "/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	printf("строка уже есть:\n");

	{
		const char *same =
			"wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n";

		if(gowithme_autostart_build(buf, sizeof(buf), same, strlen(same)) == 0)
			printf("  ok   второй раз не дописываемся\n");
		else { printf("  FAIL продублировали строку\n"); failures++; }
	}

	{
		/* Закомментированная строка тоже считается: человек её выключил
		 * намеренно, и возвращать её без спроса нельзя. */
		const char *off = "# /loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n";

		if(gowithme_autostart_build(buf, sizeof(buf), off, strlen(off)) == 0)
			printf("  ok   выключенную строку не воскрешаем\n");
		else { printf("  FAIL переписали выключенную строку\n"); failures++; }
	}

	printf("переезд с gwm.sprx:\n");

	check("старая строка получает новое имя на своём месте",
	      build(buf, sizeof(buf),
	            "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"
	            "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n");

	check("выключенная старая строка остаётся выключенной",
	      build(buf, sizeof(buf), "# /loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"),
	      "# /loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("новая строка уже есть — старая выпадает",
	      build(buf, sizeof(buf),
	            "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"
	            "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "wait xmb\r\nwait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("последняя строка без перевода строки",
	      build(buf, sizeof(buf), "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx"),
	      "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx");

	printf("удаление:\n");

	{
		/* Удаление возвращает файл ровно к тому, что было до нас. */
		const char *before[] = {
			"wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n",
			"/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n",
			"wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx",
			"wait 3\r\nwait xmb\r\n/mount_ps3/dev_hdd0/PS3ISO/Some.iso\r\n",
		};
		char after[GOWITHME_AUTOEXEC_MAX];

		for(size_t k = 0; k < sizeof(before) / sizeof(before[0]); k++)
		{
			strip(after, build(buf, sizeof(buf), before[k]));

			/* Без последнего перевода строки мы добавили свой — он остаётся. */
			char want[256];
			snprintf(want, sizeof(want), "%s%s", before[k],
			         before[k][strlen(before[k]) - 1] == '\n' ? "" : "\r\n");
			check("добавили и убрали — файл как был", after, want);
		}
	}

	check("свой файл — пустой",
	      strip(buf, "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "");

	check("чужое ожидание перед нашей строкой остаётся",
	      strip(buf, "wait 4\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "wait 4\r\n");

	printf("границы:\n");

	{
		/* Не влезаем — не трогаем вовсе: обрезанный autoexec.bat означает
		 * потерю чужой автозагрузки. */
		char big[GOWITHME_AUTOEXEC_MAX];
		size_t fill = sizeof(big) - 40;

		memset(big, 'x', fill);
		big[fill] = 0;

		if(gowithme_autostart_build(buf, sizeof(buf), big, fill) == 0)
			printf("  ok   слишком большой файл не переписываем\n");
		else { printf("  FAIL обрезали чужой файл\n"); failures++; }
	}

	if(failures) { printf("провалено: %d\n", failures); return 1; }
	printf("все проверки прошли\n");
	return 0;
}
