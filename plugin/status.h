/* Файл статуса: что плагин делает прямо сейчас.
 *
 * Других следов на консоли у плагина нет: жив ли он, дошёл ли трофей, что
 * ответил сервер — всё это должно читаться за секунду.
 *
 * Отсюда и формат: `ключ = значение`, как в gowithme.club.cfg. Разбирается тремя
 * строками и читается человеком прямо по FTP, без всякого приложения.
 * Приложение экрана состояния (app/) рисует ровно эти же поля на телевизоре.
 *
 * Файл переписывается целиком каждый цикл опроса. Поле updated и есть признак
 * жизни: если оно отстало больше чем на десяток секунд, поток не крутится.
 *
 * Значения только ASCII. Файл читает приложение на PS3, и шрифт с кириллицей
 * там появится не завтра; подписи оно рисует свои.
 *
 * Токен сюда не попадает. Файл виден по FTP и показывается на экране —
 * пишем только сам факт, что он задан.
 */

#ifndef GOWITHME_STATUS_H
#define GOWITHME_STATUS_H

#include <cell/cell_fs.h>
#include <stdint.h>
#include <stddef.h>

#include "version.h"
#include "json.h"
#include "clock.h"
#include "config.h"
#include "queue.h"
#include "session.h"
#include "account.h"
#include "trophy_cache.h"

#define GOWITHME_STATUS_FILE GOWITHME_QUEUE_DIR "/status.txt"

/* Названия игр бывают длинными, плюс полтора десятка коротких полей. */
#define GOWITHME_STATUS_MAX 1024

typedef struct
{
	/* Сырой тик, как start_tick у сессии, а не готовая метка. Момент старта
	 * наступает до первого ответа сервера, то есть до того, как выучена
	 * поправка часов, — и готовая метка осталась бы сырой навсегда. На консоли,
	 * спешащей на минуту, это давало started позже updated: время старта
	 * в будущем относительно последней записи. Поправка добавляется при выводе,
	 * когда она уже известна. */
	uint64_t started_tick;

	char hb_at[GOWITHME_ISO_LEN];
	int  hb_code;

	char sess_at[GOWITHME_ISO_LEN];
	int  sess_code;

	char trop_at[GOWITHME_ISO_LEN];
	int  trop_code;
	char trop_set[GOWITHME_TROPHY_SET_ID_MAX];
} gowithme_status_t;

static gowithme_status_t gowithme_status;
static char gowithme_status_body[GOWITHME_STATUS_MAX];

/* Отметки о последних отправках. Ставятся там, где отправка происходит, —
 * иначе статус пришлось бы собирать по возвращаемым значениям через три
 * уровня вызовов. */
static void gowithme_status_hb(int code)
{
	gowithme_iso_from_tick(gowithme_status.hb_at, gowithme_tick_now());
	gowithme_status.hb_code = code;
}

static void gowithme_status_sessions(int code)
{
	gowithme_iso_from_tick(gowithme_status.sess_at, gowithme_tick_now());
	gowithme_status.sess_code = code;
}

static void gowithme_status_trophies(int code, const char *set_id)
{
	gowithme_iso_from_tick(gowithme_status.trop_at, gowithme_tick_now());
	gowithme_status.trop_code = code;
	gowithme_copy_str(gowithme_status.trop_set, sizeof(gowithme_status.trop_set), set_id);
}

/* Значение в одну строку. Управляющие символы заменяются пробелом: в названии
 * игры живёт настоящий перенос строки (PS3 переносит длинное имя в PARAM.SFO,
 * чтобы оно легло в две строки на XMB — «Uncharted 3: Drake's Deception\nGame
 * of the Year»), и сырым его писать нельзя, иначе файл развалится на два поля. */
static char *gowithme_status_value(char *p, const char *end, const char *src)
{
	while(*src && p < end - 1)
	{
		unsigned char c = (unsigned char)*src++;
		*p++ = (c < 0x20) ? ' ' : (char)c;
	}
	*p = 0;
	return p;
}

static char *gowithme_status_key(char *p, const char *end, const char *key)
{
	p = gowithme_lit(p, end, key);
	return gowithme_lit(p, end, " = ");
}

/* Код ответа со знаком: коды самого плагина отрицательные (http.h), и без
 * знака «нет связи» (-3) читалось бы как 18446744073709551613. */
static char *gowithme_status_code(char *p, const char *end, int code)
{
	if(code < 0)
	{
		p = gowithme_lit(p, end, "-");
		return gowithme_u64(p, end, (uint64_t)(-(int64_t)code));
	}

	return gowithme_u64(p, end, (uint64_t)code);
}

/* Метка или прочерк, если события ещё не было. */
static char *gowithme_status_stamp(char *p, const char *end, const char *iso)
{
	return gowithme_lit(p, end, iso[0] ? iso : "-");
}

static void gowithme_status_write(const gowithme_config_t *cfg, const gowithme_session_t *s,
                             int net_ready)
{
	char *p = gowithme_status_body;
	const char *end = gowithme_status_body + sizeof(gowithme_status_body);
	char now[GOWITHME_ISO_LEN];
	char account[GOWITHME_ACCOUNT_MAX];
	int fd;
	uint64_t written = 0;

	gowithme_iso_from_tick(now, gowithme_tick_now());

	/* Имя профиля определяется здесь же, каждый цикл. Раньше сюда приходил
	 * снимок, сделанный при загрузке плагина, — и после смены профиля статус
	 * показывал того, кто вошёл первым, пока трофеи уже уезжали от другого.
	 * Это ровно то поле, по которому такое расхождение и ловят, врать ему
	 * нельзя. Правило то же, что у сессий и трофеев: явное имя из конфига
	 * главнее (см. account.h).
	 *
	 * Прочерк вместо имени — тоже показание: значит, текущего профиля нет
	 * (экран выбора пользователя), и обход трофеев в это время простаивает. */
	if(cfg->account[0]) gowithme_copy_str(account, sizeof(account), cfg->account);
	else gowithme_account_detect(account, sizeof(account));

	p = gowithme_status_key(p, end, "version");
	p = gowithme_lit(p, end, GOWITHME_VERSION);

	p = gowithme_status_key(p, end, "\nupdated");
	p = gowithme_lit(p, end, now);

	p = gowithme_status_key(p, end, "\nstarted");
	if(gowithme_status.started_tick)
	{
		char started[GOWITHME_ISO_LEN];
		gowithme_iso_from_tick(started, gowithme_tick_correct(gowithme_status.started_tick));
		p = gowithme_lit(p, end, started);
	}
	else p = gowithme_lit(p, end, "-");

	p = gowithme_status_key(p, end, "\naccount");
	p = gowithme_status_value(p, end, account[0] ? account : "-");

	p = gowithme_status_key(p, end, "\nserver");
	p = gowithme_status_value(p, end, cfg->host[0] ? cfg->host : "-");
	p = gowithme_lit(p, end, ":");
	p = gowithme_u64(p, end, (uint64_t)cfg->port);

	/* Не сам токен, только факт. */
	p = gowithme_status_key(p, end, "\ntoken");
	p = gowithme_lit(p, end, net_ready ? "set" : "missing");

	p = gowithme_status_key(p, end, "\nclock");
	if(gowithme_clock_synced)
	{
		int64_t off = gowithme_clock_offset / 1000000;
		p = gowithme_lit(p, end, off < 0 ? "-" : "+");
		p = gowithme_u64(p, end, (uint64_t)(off < 0 ? -off : off));
		p = gowithme_lit(p, end, "s");
	}
	else p = gowithme_lit(p, end, "not synced");

	p = gowithme_status_key(p, end, "\ngame");
	if(s->active)
	{
		p = gowithme_status_value(p, end, s->title_id);
		p = gowithme_lit(p, end, " ");
		p = gowithme_status_value(p, end, s->title);
	}
	else p = gowithme_lit(p, end, "-");

	p = gowithme_status_key(p, end, "\nsince");
	if(s->active)
	{
		char started[GOWITHME_ISO_LEN];
		gowithme_iso_from_tick(started, gowithme_tick_correct(s->start_tick));
		p = gowithme_lit(p, end, started);
	}
	else p = gowithme_lit(p, end, "-");

	/* Дальше — что и когда ответил сервер. Ради этих трёх строк всё и затевалось. */
	p = gowithme_status_key(p, end, "\nheartbeat");
	p = gowithme_status_stamp(p, end, gowithme_status.hb_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.hb_code);

	p = gowithme_status_key(p, end, "\nsessions");
	p = gowithme_status_stamp(p, end, gowithme_status.sess_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.sess_code);

	p = gowithme_status_key(p, end, "\ntrophies");
	p = gowithme_status_stamp(p, end, gowithme_status.trop_at);
	p = gowithme_lit(p, end, " ");
	p = gowithme_status_code(p, end, gowithme_status.trop_code);
	p = gowithme_lit(p, end, " ");
	p = gowithme_lit(p, end, gowithme_status.trop_set[0] ? gowithme_status.trop_set : "-");

	p = gowithme_status_key(p, end, "\nqueue");
	p = gowithme_u64(p, end, gowithme_queue_size());

	/* Сколько наборов уже разобрано и не перечитывается. */
	p = gowithme_status_key(p, end, "\nsets");
	p = gowithme_u64(p, end, (uint64_t)gowithme_trophy_cache.count);

	p = gowithme_lit(p, end, "\n");

	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777); /* уже есть — вернёт ошибку, это нормально */

	if(cellFsOpen(GOWITHME_STATUS_FILE,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return;

	cellFsWrite(fd, gowithme_status_body, (uint64_t)(p - gowithme_status_body), &written);
	cellFsClose(fd);
}

#endif /* GOWITHME_STATUS_H */
