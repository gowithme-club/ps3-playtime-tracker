/* gowithme.club для PS3 — резидентный VSH-плагин.
 *
 * Опрашивает, что запущено, собирает закрытые сессии в очередь на диске
 * и отправляет их на сервер, плюс heartbeat раз в минуту.
 * Протокол: docs/ingest-api-v1-client.md.
 *
 * Каркас модуля повторяет wm_vsh_menu из webMAN MOD (GPLv3) буквально.
 * Это не стилистика, а требование: module_start исполняется как поток внутри
 * vsh и обязан завершить себя через _sys_ppu_thread_exit. Если просто вернуть
 * значение, XMB зависает намертво.
 */

#include <sys/syscall.h>
#include <sys/prx.h>
#include <sys/ppu_thread.h>
#include <sys/timer.h>

#include <stddef.h>
#include <stdint.h>

#include "version.h"
#include "str.h"

SYS_MODULE_INFO(gowithme_club, 0, 1, 0);
SYS_MODULE_START(gowithme_start);
SYS_MODULE_STOP(gowithme_stop);

int gowithme_start(uint64_t arg);
int gowithme_stop(void);

#define GOWITHME_THREAD_NAME      "gowithme_club_thread"
#define GOWITHME_STOP_THREAD_NAME "gowithme_club_stop_thread"

/* Приоритет и стек — как у poll_thread в webMAN, а не как у vsh_menu.
 * Это принципиально: gameInfo уходит вглубь paf, и на 8 КБ стека,
 * которых хватает оверлею vsh_menu, консоль виснет на первом же опросе.
 * webMAN на тот же вызов отводит 48 КБ. */
#define GOWITHME_THREAD_PRIO   0xA00
#define GOWITHME_THREAD_STACK  0xC000

/* Стоп-поток ничего тяжёлого не делает, ему хватает малого стека. */
#define GOWITHME_STOP_STACK    0x2000

/* Ждём, пока поднимется XMB: слишком раннее уведомление не покажется.
 * Десяти секунд хватает — autoexec.bat грузит плагин уже после «wait xmb». */
#define GOWITHME_BOOT_DELAY_SEC 10

/* Как часто спрашиваем, что запущено. */
#define GOWITHME_POLL_SEC 10

/* Heartbeat раз в 60 секунд, как просит документ сервера. */
#define GOWITHME_HEARTBEAT_POLLS 6

/* В заголовках SDK такой константы нет, vsh_menu определяет её у себя. */
#define GOWITHME_THREAD_NONE ((sys_ppu_thread_t)-1)

static sys_ppu_thread_t gowithme_tid = GOWITHME_THREAD_NONE;
static volatile int gowithme_running = 0;

/* Рабочий поток выставляет это последним действием. Нужен, чтобы не
 * освобождать память модуля, пока в ней ещё исполняется код: join сам по себе
 * доверия не заслуживает, если tid успел устареть. */
static volatile int gowithme_thread_done = 0;

/* Сколько ждём подтверждения выхода, прежде чем сдаться и всё равно
 * освобождать память: висеть в выгрузке вечно хуже, чем рискнуть. */
#define GOWITHME_STOP_WAIT_SEC 5

/* Выход из потока напрямую сисколлом — так делает vsh_menu. */
static inline void _sys_ppu_thread_exit(uint64_t val)
{
	system_call_1(41, val);
}

static inline sys_prx_id_t prx_get_module_id_by_address(void *addr)
{
	system_call_1(461, (uint64_t)(uint32_t)addr);
	return (int32_t)p1;
}

/* Таблица экспортов vsh лежит по фиксированному адресу внутри процесса vsh.self.
 * Идём по ней, находим модуль по имени и функцию по её NID. */
static void *getNIDfunc(const char *vsh_module, uint32_t fnid)
{
	uint32_t table = (*(uint32_t *)0x1008C) + 0x984;

	while(*(uint32_t *)table)
	{
		uint32_t *export_stru_ptr = (uint32_t *)*(uint32_t *)table;
		const char *lib_name_ptr = (const char *)*(uint32_t *)((char *)export_stru_ptr + 0x10);

		/* Сравниваем имя целиком: у wm_proxy тут strncmp по длине найденного
		 * имени, и более короткое имя может совпасть с чужим модулем. */
		if(gowithme_strcmp(vsh_module, lib_name_ptr) == 0)
		{
			uint32_t lib_fnid_ptr = *(uint32_t *)((char *)export_stru_ptr + 0x14);
			uint32_t lib_func_ptr = *(uint32_t *)((char *)export_stru_ptr + 0x18);
			uint16_t count = *(uint16_t *)((char *)export_stru_ptr + 6);

			for(uint16_t i = 0; i < count; i++)
			{
				if(fnid == *(uint32_t *)((char *)lib_fnid_ptr + i * 4))
					return (void **)*((uint32_t *)(lib_func_ptr) + i);
			}
		}
		table += 4;
	}
	return NULL;
}

/* Показывать ли уведомления. Выставляется из конфига (popups), до его чтения
 * считаем, что да: молчащий по умолчанию плагин выглядит как неработающий. */
static int gowithme_popups = 1;

/* vshtask: уведомление в правом верхнем углу XMB */
static void show_msg(const char *msg)
{
	if(!gowithme_popups) return;

	int (*vshtask_notify)(int, const char *) = getNIDfunc("vshtask", 0xA02D46E7);
	if(vshtask_notify) vshtask_notify(0, msg);
}

#include "game.h"
#include "account.h"
#include "session.h"
#include "status.h"
#include "upload.h"
#include "autostart.h"
#include "migrate.h"
#include "msg.h"
#include "trophy_upload.h"

/* Сон дольками по секунде с проверкой флага.
 *
 * Одним куском спать нельзя: выгрузка ждёт выхода рабочего потока, а поток
 * замечает флаг только когда просыпается. Десятисекундный сон превращал
 * unloadprx в десятисекундную паузу внутри vsh — и это ещё лучший случай. */
static void gowithme_sleep(unsigned seconds)
{
	for(unsigned i = 0; i < seconds && gowithme_running; i++) sys_timer_sleep(1);
}

/* Отложенное уведомление о закрытой сессии: текст готов, показать его надо
 * следующим циклом, когда XMB уже нарисован. */
static int  gowithme_notify_pending = 0;
static char gowithme_notify_msg[GOWITHME_MSG_MAX];

/* Пропись в автозагрузку — при первом же успешном ответе сервера, в какой бы
 * момент он ни случился. Не только на старте: сеть на консоли может подняться
 * позже плагина, а токен — появиться в конфиге уже после загрузки, и тогда
 * единственная попытка на старте не состоялась бы вовсе.
 *
 * Попытка одна на запуск. Ответ 200 означает, что плагин поднялся, токен
 * верный и сеть есть, — раньше этого прописываться нельзя. А после — файл
 * под нами не меняется: строку либо дописали, либо она там уже была, либо мы
 * сознательно не тронули файл. Перечитывать его каждую минуту незачем.
 */
static int gowithme_autostart_pending = 1;

static void gowithme_autostart_try(int code, const gowithme_config_t *cfg)
{
	if(code != 200 || !cfg->autostart || !gowithme_autostart_pending) return;

	if(gowithme_autostart_ensure()) show_msg(gowithme_msg_autostart());

	gowithme_autostart_pending = 0;
}

/* Первый запрос с токеном — на старте и когда токен появился или сменился на
 * ходу. Его ответ приносит поправку часов. Удачу не показываем: о ней уже
 * сказало уведомление перед запросом. Отказ показываем словами — с ним
 * человек пойдёт в настройки или в поддержку. */
static void gowithme_first_heartbeat(const gowithme_config_t *cfg, const gowithme_session_t *session)
{
	int code = gowithme_send_heartbeat(cfg, session);

	gowithme_autostart_try(code, cfg);

	if(code != 200)
	{
		char msg[GOWITHME_MSG_MAX];

		gowithme_msg_offline(msg, sizeof(msg), code);
		show_msg(msg);
	}
}

static void gowithme_thread(uint64_t arg)
{
	(void)arg;

	gowithme_sleep(GOWITHME_BOOT_DELAY_SEC);

	gowithme_config_t cfg;
	gowithme_session_t session;
	char account[GOWITHME_ACCOUNT_MAX];

	gowithme_session_init(&session);

	/* Выгрузили, пока мы ждали XMB, — уходим не начиная работу: иначе
	 * впереди ещё конфиг, уведомление и heartbeat со своими таймаутами. */
	if(!gowithme_running) { gowithme_thread_done = 1; sys_ppu_thread_exit(0); }

	/* Язык уведомлений — до первого из них (lang.h). */
	gowithme_lang_read();

	/* Плагин до 1.1.0 ещё в памяти — рядом с ним не работаем (migrate.h):
	 * говорим, что делать, и уходим тем же путём, что и при выгрузке. */
	if(gowithme_legacy_loaded())
	{
		show_msg(gowithme_msg_legacy());
		gowithme_thread_done = 1;
		sys_ppu_thread_exit(0);
	}

	/* Конфиг и очередь со старыми именами — до первого чтения (migrate.h). */
	gowithme_migrate_legacy();

	/* Замена очереди, оборванная выключением (queue.h). */
	gowithme_queue_recover();

	/* Прошивка и пейлоад — для скобок у консоли на сайте (system.h). */
	gowithme_system_read();

	/* Анонимный идентификатор консоли — для heartbeat (console_id.h). */
	gowithme_console_id_read();

	int net_ready = gowithme_config_load(&cfg);
	gowithme_popups = cfg.popups;

	/* Имя профиля определяется на старте каждой сессии, а не один раз.
	 * Здесь — только для уведомления о загрузке: кого плагин видит текущим
	 * в эту секунду. Дальше по коду этот снимок не расходится, статус
	 * перечитывает имя сам каждым циклом (см. status.h). */
	if(cfg.account[0]) gowithme_copy_str(account, sizeof(account), cfg.account);
	else gowithme_account_detect(account, sizeof(account));

	{
		char msg[GOWITHME_MSG_MAX];

		gowithme_msg_started(msg, sizeof(msg), net_ready, account);
		show_msg(msg);
	}

	/* Момент старта в статусе: по нему видно, пережил ли плагин перезагрузку
	 * консоли и когда его последний раз поднимали. Тик сырой — поправку
	 * status.h добавит при выводе, когда она будет выучена. */
	gowithme_status.started_tick = gowithme_tick_raw();

	/* Синхронизируем часы до входа в цикл: иначе сессия, закрывшаяся в первые
	 * полминуты, уедет с некорректированными метками. Ответ на этот запрос
	 * и приносит поправку. */
	if(net_ready) gowithme_first_heartbeat(&cfg, &session);

	/* Прошлый запуск мог кончиться посреди игры — консоль выключили, не
	 * выходя в XMB. Его сессия лежит снимком (checkpoint.h) и уходит в
	 * очередь здесь: после heartbeat, чтобы поправка часов уже была, и до
	 * цикла, где первый же снимок нового запуска её затёр бы. */
	if(gowithme_checkpoint_recover() && net_ready && gowithme_running)
		gowithme_upload_sessions(&cfg, NULL, NULL);

	uint32_t polls_since_hb = 0;

	while(gowithme_running)
	{
		/* Секунда сверху к паузе цикла: перехода игра→XMB десяти секунд
		 * хватает не всегда, а тост, попавший в заставку, теряется целиком. */
		if(gowithme_notify_pending)
		{
			sys_timer_sleep(1);
			show_msg(gowithme_notify_msg);
			gowithme_notify_pending = 0;
		}

		gowithme_game_t game;
		int playing = gowithme_get_game(&game);

		if(gowithme_session_update(&session, &game, playing, cfg.account))
		{
			int code = 0;
			int outcome = GOWITHME_REPLY_UNKNOWN;
			uint32_t total = 0;

			if(net_ready && gowithme_running)
			{
				/* Закрытая сессия уже в очереди — отправляем сразу. Ответ
				 * приносит итог за игру для уведомления. */
				code = gowithme_upload_sessions(&cfg, &outcome, &total);

				/* И сразу же heartbeat: иначе дашборд узнает о смене игры
				 * только через минуту. Приём из Switch-клиента. */
				gowithme_send_heartbeat(&cfg, &session);

				/* «Отправлено» — только если очередь после этого пуста.
				 * Батч ограничен четырьмя килобайтами (upload.h), и при
				 * накопленном офлайне закрытая только что сессия могла
				 * в него не попасть: код 200 тогда про чужие записи. */
				if(code == 200 && gowithme_queue_size()) code = 0;
			}

			/* Уведомление не показывается здесь, а откладывается на
			 * следующий цикл: показ в момент закрытия сессии проигрывает
			 * гонку с чёрной заставкой перехода игра→XMB, и тост пропадает
			 * незамеченным.
			 *
			 * По возвращаемому значению gowithme_session_update показывать нельзя,
			 * оно истинно и на старте игры; признак закрытия ставит сама
			 * сессия (session.h). */
			if(gowithme_last_closed.valid)
			{
				/* Ответ 200 — ещё не «записано»: эту сессию сервер мог и не
				 * взять (reply.h). Утилиту, которую он не считает игрой,
				 * провожаем молча: говорить о ней нечего. */
				if(code == 200 && outcome == GOWITHME_REPLY_REFUSED) code = GOWITHME_MSG_REFUSED;

				if(!(code == 200 && outcome == GOWITHME_REPLY_NOT_GAME))
				{
					gowithme_msg_session(gowithme_notify_msg, sizeof(gowithme_notify_msg),
					                gowithme_last_closed.title, gowithme_last_closed.seconds,
					                total, net_ready, code);
					gowithme_notify_pending = 1;
				}

				gowithme_last_closed.valid = 0;
			}

			polls_since_hb = 0;
		}

		if(net_ready && gowithme_running && ++polls_since_hb >= GOWITHME_HEARTBEAT_POLLS)
		{
			gowithme_autostart_try(gowithme_send_heartbeat(&cfg, &session), &cfg);

			/* Очередь могла не уехать раньше из-за сети — пробуем снова. */
			if(gowithme_queue_size()) gowithme_upload_sessions(&cfg, NULL, NULL);

			polls_since_hb = 0;
		}

		/* Трофеи проверяем каждый цикл: круг по неизменившимся наборам — это
		 * один cellFsStat на набор, дешевле одного heartbeat. Отдельного
		 * расписания больше нет, и «контрольный проход раз в полчаса» тоже:
		 * при таком опросе выбитый трофей уезжает за десяток секунд, а не
		 * ждёт своей очереди. Дорогая часть по-прежнему одна за цикл. */
		if(net_ready && gowithme_running) gowithme_trophy_scan(&cfg);

		/* Статус пишется каждым циклом и без сети тоже: без токена он —
		 * единственный способ понять, что плагин вообще поднялся. Поле
		 * updated и есть признак жизни. */
		gowithme_status_write(&cfg, &session, net_ready);

		/* Снимок открытой сессии — тем же циклом, что и статус: потеря при
		 * выключении посреди игры не больше одного опроса. И без сети тоже:
		 * очередь копится и офлайн. */
		gowithme_session_checkpoint(&session);

		/* Конфиг перечитывается каждым циклом: токен вписывают уже после
		 * загрузки плагина, а новая привязка заменяет его другим, и
		 * перезагрузки консоли ни то ни другое требовать не должно. Меняет
		 * что-то только другой токен из целого файла (config.h). */
		if(gowithme_running && gowithme_config_refresh(&cfg))
		{
			net_ready = 1;
			gowithme_popups = cfg.popups;
			show_msg(gowithme_msg_token_found());

			/* С новым токеном сервер может видеть другое устройство: трофеи
			 * уходят ему заново, а о консоли сайт узнаёт сразу. */
			gowithme_trophy_restart();
			gowithme_first_heartbeat(&cfg, &session);
			polls_since_hb = 0;
		}

		gowithme_sleep(GOWITHME_POLL_SEC);
	}

	gowithme_thread_done = 1;
	sys_ppu_thread_exit(0);
}

static void gowithme_stop_thread(uint64_t arg)
{
	(void)arg;

	gowithme_running = 0;

	uint64_t exit_code;
	if(gowithme_tid != GOWITHME_THREAD_NONE) sys_ppu_thread_join(gowithme_tid, &exit_code);

	/* Join мог вернуться и по устаревшему tid. Ждём подтверждения от самого
	 * потока, но не бесконечно: зависшая выгрузка вешает vsh так же надёжно,
	 * как всё остальное. */
	for(int i = 0; i < GOWITHME_STOP_WAIT_SEC && !gowithme_thread_done; i++)
		sys_timer_sleep(1);

	sys_ppu_thread_exit(0);
}

/* Освобождение памяти модуля перед выгрузкой. */
static void finalize_module(void)
{
	uint64_t meminfo[5];

	sys_prx_id_t prx = prx_get_module_id_by_address(finalize_module);

	meminfo[0] = 0x28;
	meminfo[1] = 2;
	meminfo[3] = 0;

	system_call_3(482, prx, 0, (uint64_t)(uint32_t)meminfo);
}

int gowithme_start(uint64_t arg)
{
	gowithme_running = 1;

	sys_ppu_thread_create(&gowithme_tid, gowithme_thread, arg,
	                      GOWITHME_THREAD_PRIO, GOWITHME_THREAD_STACK, 1, GOWITHME_THREAD_NAME);

	/* Обязательно: этот поток должен завершиться сам, иначе vsh встаёт колом. */
	_sys_ppu_thread_exit(0);
	return SYS_PRX_RESIDENT;
}

int gowithme_stop(void)
{
	sys_ppu_thread_t t;
	uint64_t exit_code;

	int ret = sys_ppu_thread_create(&t, gowithme_stop_thread, 0,
	                                0, GOWITHME_STOP_STACK, 1, GOWITHME_STOP_THREAD_NAME);
	if(ret == 0) sys_ppu_thread_join(t, &exit_code);

	/* Между sys_ppu_thread_exit рабочего потока и фактическим освобождением
	 * его стека проходит ненулевое время, а finalize_module отдаёт память
	 * модуля — вместе с кодом, который в этот момент ещё доисполняется.
	 * Секунда паузы стоит дёшево, отладка зависшего XMB — дорого. */
	sys_timer_sleep(1);

	finalize_module();

	_sys_ppu_thread_exit(0);
	return SYS_PRX_STOP_OK;
}
