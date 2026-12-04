/* Самопропись в автозагрузку.
 *
 * Единственный пункт установки, где человеку приходилось править системный
 * файл руками, — строка в /dev_hdd0/autoexec.bat. Плагин живёт внутри vsh
 * и до этого файла дотягивается сам, так что дописывает себя туда.
 *
 * Три правила, из которых всё остальное следует:
 *
 * 1. **Прописываемся только после подтверждённой работы** — после первого
 *    ответа 200 от сервера. К этому моменту доказано, что плагин поднялся,
 *    токен верный и сеть есть. Прописать себя раньше значит рискнуть тем,
 *    что при каждой загрузке консоли будет подниматься заведомо бесполезный
 *    (а в худшем случае — роняющий XMB) модуль.
 *
 * 2. **Чужое не трогаем.** В файле обычно уже живут другие плагины; наша
 *    строка дописывается к ним в конец, а не вместо. Если своя строка уже
 *    есть — не делаем ничего, сколько бы раз ни перезапускались.
 *
 * 3. **Не понимаем — не трогаем.** Файл больше буфера мы не переписываем
 *    вовсе: лучше не прописаться и оставить это человеку, чем обрезать
 *    чужую автозагрузку по границе буфера.
 *
 * Переводы строк — CRLF: именно так выглядит рабочий файл на консоли.
 * Запись идёт через временный файл с переименованием, как в queue.h, —
 * оборванная запись autoexec.bat стоила бы человеку автозагрузки целиком.
 * Если переименование всё же не прошло, старый файл к этому моменту уже
 * удалён, поэтому новое содержимое (в нём и чужие строки целиком) пишется
 * на место напрямую.
 *
 * До 1.1.0 плагин назывался gwm.sprx. Его строку новая версия переписывает
 * на своё имя на том же месте — и выключенную (за решёткой) тоже, чтобы
 * она так и осталась выключенной. Это часть переезда (migrate.h) и уходит
 * вместе с ним.
 *
 * Сборка нового содержимого отделена от файловых операций и проверяется
 * хостовым тестом (tests/autostart_test.c).
 */

#ifndef GOWITHME_AUTOSTART_H
#define GOWITHME_AUTOSTART_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "json.h"   /* gowithme_lit */

#define GOWITHME_AUTOEXEC_FILE "/dev_hdd0/autoexec.bat"
#define GOWITHME_AUTOEXEC_TMP  "/dev_hdd0/autoexec.tmp"

#define GOWITHME_PLUGIN_PATH   "/dev_hdd0/plugins/gowithme.club.sprx"
#define GOWITHME_LEGACY_PLUGIN_PATH "/dev_hdd0/plugins/gwm.sprx"
#define GOWITHME_LOAD_LINE     "/loadprx.ps3?prx=" GOWITHME_PLUGIN_PATH

/* Сколько готовы прочитать и переписать. Реальные файлы — сотни байт. */
#define GOWITHME_AUTOEXEC_MAX  2048

/* Есть ли подстрока. Своего strstr у нас нет — libc в плагине не линкуется. */
static int gowithme_has_substr(const char *hay, size_t hay_len, const char *needle)
{
	size_t n = gowithme_strlen(needle);

	if(n > hay_len) return 0;

	for(size_t i = 0; i + n <= hay_len; i++)
		if(gowithme_strncmp(hay + i, needle, n) == 0) return 1;

	return 0;
}

/* Строки со старым именем: первая получает новое имя на своём месте,
 * остальные — и все, если новая строка уже есть, — выпадают. Чужие строки
 * копируются как были. Возвращает длину или 0, если не влезаем. */
static size_t gowithme_autostart_rename(char *out, size_t out_size,
                                   const char *existing, size_t existing_len)
{
	const size_t old_len = gowithme_strlen(GOWITHME_LEGACY_PLUGIN_PATH);
	const size_t new_len = gowithme_strlen(GOWITHME_PLUGIN_PATH);
	int have_new = gowithme_has_substr(existing, existing_len, GOWITHME_PLUGIN_PATH);
	char *p = out;
	const char *end = out + out_size;
	size_t i = 0;

	while(i < existing_len)
	{
		size_t start = i;
		while(i < existing_len && existing[i] != '\n') i++;
		if(i < existing_len) i++;          /* перевод строки — часть строки */

		const char *line = existing + start;
		size_t len = i - start;

		if(!gowithme_has_substr(line, len, GOWITHME_LEGACY_PLUGIN_PATH))
		{
			if((size_t)(end - p) <= len) return 0;
			for(size_t k = 0; k < len; k++) *p++ = line[k];
			continue;
		}

		if(have_new) continue;
		have_new = 1;

		if((size_t)(end - p) <= len + new_len) return 0;
		for(size_t k = 0; k < len; )
		{
			if(k + old_len <= len && gowithme_strncmp(line + k, GOWITHME_LEGACY_PLUGIN_PATH, old_len) == 0)
			{
				p = gowithme_lit(p, end, GOWITHME_PLUGIN_PATH);
				k += old_len;
			}
			else *p++ = line[k++];
		}
	}

	return (size_t)(p - out);
}

/* Собирает новое содержимое autoexec.bat. Возвращает его длину или 0, если
 * делать ничего не надо (строка уже есть) либо нельзя (не влезаем).
 * Строку со старым именем переписывает на новое (gowithme_autostart_rename).
 *
 * existing может быть пустым — это случай «файла нет». Тогда пишем полный
 * блок с ожиданием XMB. Если файл есть, но ожидания в нём нет, блок тоже
 * пишем целиком: без «wait xmb» команда может выполниться раньше, чем XMB
 * будет готов, а ранняя загрузка плагина роняет консоль.
 */
static size_t gowithme_autostart_build(char *out, size_t out_size,
                                  const char *existing, size_t existing_len)
{
	static const char head[] = "wait xmb\r\nwait 5\r\n";
	static const char gap[]  = "wait 3\r\n";
	static const char line[] = GOWITHME_LOAD_LINE "\r\n";

	char *p = out;
	const char *end = out + out_size;

	if(gowithme_has_substr(existing, existing_len, GOWITHME_LEGACY_PLUGIN_PATH))
		return gowithme_autostart_rename(out, out_size, existing, existing_len);

	if(gowithme_has_substr(existing, existing_len, GOWITHME_PLUGIN_PATH)) return 0;

	/* Считаем заранее: обрезанный autoexec.bat хуже неприписанного. */
	size_t need = existing_len + gowithme_strlen(line) + 2;
	need += gowithme_has_substr(existing, existing_len, "wait xmb") ? gowithme_strlen(gap)
	                                                           : gowithme_strlen(head);
	if(need >= out_size) return 0;

	for(size_t i = 0; i < existing_len; i++) *p++ = existing[i];

	if(existing_len)
	{
		/* Дописываемся с новой строки, чем бы ни кончался чужой файл. */
		if(p[-1] != '\n') { *p++ = '\r'; *p++ = '\n'; }

		p = gowithme_lit(p, end, gowithme_has_substr(existing, existing_len, "wait xmb")
		                    ? gap : head);
	}
	else p = gowithme_lit(p, end, head);

	p = gowithme_lit(p, end, line);

	return (size_t)(p - out);
}

/* Строка без перевода строки равна text. */
static int gowithme_line_is(const char *line, size_t len, const char *text)
{
	while(len && (line[len - 1] == '\n' || line[len - 1] == '\r')) len--;
	return len == gowithme_strlen(text) && gowithme_strncmp(line, text, len) == 0;
}

/* Обратное gowithme_autostart_build: файл без нашей строки и без ожидания,
 * которое та поставила прямо перед ней («wait 3» или «wait xmb» с
 * «wait 5»). Чужие строки копируются как были. Строки только выпадают,
 * поэтому out не меньше existing. Возвращает длину. Нужно только установщику. */
static __attribute__((unused)) size_t gowithme_autostart_strip(char *out, const char *existing, size_t existing_len)
{
	size_t n = 0, i = 0;
	long last = -1, before = -1;       /* начала двух последних строк в out */

	while(i < existing_len)
	{
		size_t start = i;
		while(i < existing_len && existing[i] != '\n') i++;
		if(i < existing_len) i++;

		const char *line = existing + start;
		size_t len = i - start;

		if(gowithme_has_substr(line, len, GOWITHME_PLUGIN_PATH))
		{
			if(last >= 0 && gowithme_line_is(out + last, n - last, "wait 3")) n = last;
			else if(before >= 0 && gowithme_line_is(out + last, n - last, "wait 5") &&
			        gowithme_line_is(out + before, last - before, "wait xmb")) n = before;
			last = before = -1;
			continue;
		}

		before = last;
		last = (long)n;
		for(size_t k = 0; k < len; k++) out[n++] = line[k];
	}

	return n;
}

#ifndef GOWITHME_HOST_TEST

#include <cell/cell_fs.h>

static char gowithme_autoexec_buf[GOWITHME_AUTOEXEC_MAX];
static char gowithme_autoexec_new[GOWITHME_AUTOEXEC_MAX];

/* Возвращает 1, если строка была дописана именно сейчас. */
static int gowithme_autostart_ensure(void)
{
	int fd;
	uint64_t got = 0, put = 0;

	if(cellFsOpen(GOWITHME_AUTOEXEC_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) == CELL_FS_SUCCEEDED)
	{
		if(cellFsRead(fd, gowithme_autoexec_buf, sizeof(gowithme_autoexec_buf), &got)
		   != CELL_FS_SUCCEEDED) got = 0;

		cellFsClose(fd);

		/* Файл не поместился целиком — переписывать его нельзя. */
		if(got >= sizeof(gowithme_autoexec_buf)) return 0;
	}

	size_t len = gowithme_autostart_build(gowithme_autoexec_new, sizeof(gowithme_autoexec_new),
	                                 gowithme_autoexec_buf, (size_t)got);
	if(!len) return 0;

	if(cellFsOpen(GOWITHME_AUTOEXEC_TMP,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	int ret = cellFsWrite(fd, gowithme_autoexec_new, len, &put);
	cellFsClose(fd);

	/* Записалось не всё — оставляем автозагрузку как была. */
	if(ret != CELL_FS_SUCCEEDED || put != len)
	{
		cellFsUnlink(GOWITHME_AUTOEXEC_TMP);
		return 0;
	}

	cellFsUnlink(GOWITHME_AUTOEXEC_FILE);

	if(cellFsRename(GOWITHME_AUTOEXEC_TMP, GOWITHME_AUTOEXEC_FILE) == CELL_FS_SUCCEEDED)
		return 1;

	/* Переименование не прошло, а старого файла уже нет. Новое содержимое
	 * включает в себя и чужие строки целиком, поэтому кладём его на место
	 * напрямую: остаться без autoexec.bat человек из-за нас не должен. */
	if(cellFsOpen(GOWITHME_AUTOEXEC_FILE,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	put = 0;
	ret = cellFsWrite(fd, gowithme_autoexec_new, len, &put);
	cellFsClose(fd);

	return (ret == CELL_FS_SUCCEEDED && put == len);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_AUTOSTART_H */
