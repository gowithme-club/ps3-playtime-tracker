/* Конфигурация плагина.
 *
 * Лежит рядом с самим плагином: /dev_hdd0/plugins/gowithme.club.cfg
 *
 *   token   = ...
 *   account = Player      # если имя на сервере должно отличаться от профиля
 *   popups  = true        # уведомления в XMB; false — работать молча
 *   autostart = true      # сам пропишется в autoexec.bat; false — не трогать
 *   host    = gowithme.club
 *   port    = 80
 *
 * Без файла или без токена плагин не делает ни одного сетевого запроса —
 * это важное свойство для штуки, которая раздаётся комьюнити: пока человек
 * сам не вписал токен, наружу не уходит вообще ничего.
 *
 * Разбор строк отделён от файловых операций и проверяется хостовым тестом;
 * чтение самого файла под GOWITHME_HOST_TEST не собирается.
 */

#ifndef GOWITHME_CONFIG_H
#define GOWITHME_CONFIG_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

#define GOWITHME_CONFIG_FILE "/dev_hdd0/plugins/gowithme.club.cfg"

#define GOWITHME_TOKEN_MAX 128
#define GOWITHME_ACCOUNT_MAX 64
#define GOWITHME_HOST_MAX  96

typedef struct
{
	char     token[GOWITHME_TOKEN_MAX];
	char     account[GOWITHME_ACCOUNT_MAX];
	char     host[GOWITHME_HOST_MAX];
	uint16_t port;
	/* Показывать ли уведомления в XMB. По умолчанию да: человек, поставивший
	 * плагин, должен увидеть, что тот жив, не заглядывая в status.txt. */
	int      popups;
	/* Дописывать ли себя в autoexec.bat после первого успешного ответа
	 * сервера. Кому автозагрузка не нужна или у кого свой порядок загрузки
	 * плагинов — ставит false, и файл остаётся нетронутым. */
	int      autostart;
	int      valid;
} gowithme_config_t;

static void gowithme_cfg_defaults(gowithme_config_t *c)
{
	c->token[0] = 0;
	c->account[0] = 0;
	gowithme_copy_str(c->host, sizeof(c->host), "gowithme.club");
	c->port = 80;
	c->popups = 1;
	c->autostart = 1;
	c->valid = 0;
}

/* Обрезка пробелов и кавычек по краям значения. */
static void gowithme_trim(char *s)
{
	char *b = s;
	while(*b == ' ' || *b == '\t' || *b == '"') b++;

	char *e = b;
	while(*e) e++;
	while(e > b && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' ||
	                e[-1] == '\n' || e[-1] == '"')) e--;
	*e = 0;

	if(b != s) { char *d = s; while(*b) *d++ = *b++; *d = 0; }
}

/* Сравнение без учёта регистра: в конфиге пишут и true, и True, и TRUE. */
static int gowithme_strcmp_ci(const char *a, const char *b)
{
	for(;; a++, b++)
	{
		char x = *a, y = *b;

		if(x >= 'A' && x <= 'Z') x = (char)(x + 32);
		if(y >= 'A' && y <= 'Z') y = (char)(y + 32);

		if(x != y) return (int)((unsigned char)x - (unsigned char)y);
		if(!x) return 0;
	}
}

/* true/false, yes/no, on/off, 1/0. Непонятное значение оставляет как было:
 * опечатка в конфиге не должна молча выключать то, чего человек не просил. */
static int gowithme_cfg_bool(const char *val, int fallback)
{
	if(gowithme_strcmp_ci(val, "true") == 0 || gowithme_strcmp_ci(val, "yes") == 0 ||
	   gowithme_strcmp_ci(val, "on")   == 0 || gowithme_strcmp(val, "1") == 0) return 1;

	if(gowithme_strcmp_ci(val, "false") == 0 || gowithme_strcmp_ci(val, "no") == 0 ||
	   gowithme_strcmp_ci(val, "off")   == 0 || gowithme_strcmp(val, "0") == 0) return 0;

	return fallback;
}

/* Разбор одной строки вида "ключ = значение". Комментарии с # и ; игнорируются. */
static void gowithme_cfg_line(gowithme_config_t *c, char *line)
{
	while(*line == ' ' || *line == '\t') line++;
	if(!*line || *line == '#' || *line == ';') return;

	char *eq = line;
	while(*eq && *eq != '=') eq++;
	if(!*eq) return;

	*eq = 0;
	char *key = line, *val = eq + 1;

	gowithme_trim(key);
	gowithme_trim(val);

	if(gowithme_strcmp(key, "token") == 0)     gowithme_copy_str(c->token, sizeof(c->token), val);
	else if(gowithme_strcmp(key, "account") == 0) gowithme_copy_str(c->account, sizeof(c->account), val);
	else if(gowithme_strcmp(key, "popups") == 0) c->popups = gowithme_cfg_bool(val, c->popups);
	else if(gowithme_strcmp(key, "autostart") == 0) c->autostart = gowithme_cfg_bool(val, c->autostart);
	else if(gowithme_strcmp(key, "host") == 0) gowithme_copy_str(c->host,  sizeof(c->host),  val);
	else if(gowithme_strcmp(key, "port") == 0)
	{
		uint32_t p = 0;
		for(const char *q = val; *q >= '0' && *q <= '9'; q++) p = p * 10 + (uint32_t)(*q - '0');
		if(p > 0 && p < 65536) c->port = (uint16_t)p;
	}
}

/* Перенимает конфиг, только что прочитанный из файла, если в нём другой
 * токен. Возвращает 1, если перенял.
 *
 * Файл перечитывается каждым циклом опроса (main.c): токен вписывают уже
 * после загрузки плагина, а новая привязка заменяет его другим. Прочитанное
 * без токена — файла нет, он пуст, его как раз переписывают — рабочий конфиг
 * не трогает. Тот же токен тоже ничего не меняет: по нему и видно, что файл
 * прежний.
 *
 * Поля копируются по одному: присваивание структуры целиком компилятор
 * превращает в memcpy, а libc в плагин не линкуется. */
static int gowithme_cfg_adopt(gowithme_config_t *held, const gowithme_config_t *fresh)
{
	if(!fresh->token[0] || gowithme_strcmp(fresh->token, held->token) == 0) return 0;

	gowithme_copy_str(held->token, sizeof(held->token), fresh->token);
	gowithme_copy_str(held->account, sizeof(held->account), fresh->account);
	gowithme_copy_str(held->host, sizeof(held->host), fresh->host);
	held->port = fresh->port;
	held->popups = fresh->popups;
	held->autostart = fresh->autostart;
	held->valid = 1;

	return 1;
}

#ifndef GOWITHME_HOST_TEST

#include <cell/cell_fs.h>

static int gowithme_config_load(gowithme_config_t *c)
{
	int fd;
	uint64_t got = 0;
	char buf[512];

	gowithme_cfg_defaults(c);

	if(cellFsOpen(GOWITHME_CONFIG_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return 0;

	int ret = cellFsRead(fd, buf, sizeof(buf) - 1, &got);
	cellFsClose(fd);

	if(ret != CELL_FS_SUCCEEDED || got == 0) return 0;
	buf[got] = 0;

	char *line = buf;
	while(*line)
	{
		char *nl = line;
		while(*nl && *nl != '\n') nl++;

		int last = (*nl == 0);
		*nl = 0;
		gowithme_cfg_line(c, line);

		if(last) break;
		line = nl + 1;
	}

	c->valid = (c->token[0] != 0);
	return c->valid;
}

/* Перечитывает файл и перенимает его, если токен в нём другой. */
static int gowithme_config_refresh(gowithme_config_t *held)
{
	gowithme_config_t fresh;

	gowithme_config_load(&fresh);

	return gowithme_cfg_adopt(held, &fresh);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CONFIG_H */
