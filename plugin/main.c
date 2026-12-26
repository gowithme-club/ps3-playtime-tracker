/* gowithme.club for PS3: a resident VSH plugin.
 *
 * Polls what is running, collects closed sessions into a queue on disk
 * and sends them to the server, plus a heartbeat once a minute.
 * Protocol: docs/ingest-api-v1-client.md.
 *
 * The module skeleton repeats wm_vsh_menu from webMAN MOD (GPLv3) literally.
 * This is not style but a requirement: module_start runs as a thread inside
 * vsh and must end itself through _sys_ppu_thread_exit. If it simply returns
 * a value, the XMB hangs for good.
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
#define GOWITHME_WORK_THREAD_NAME "gowithme_club_work_thread"
#define GOWITHME_STOP_THREAD_NAME "gowithme_club_stop_thread"

/* The plugin is two threads. One stays and only waits, on a small stack; the work
 * of a cycle is done by the other, which lives for as long as the work takes. The
 * big stack is the one part of the plugin vsh can have back, and a starting game
 * needs it (memory.h).
 *
 * Priority and stack of the work are as for poll_thread in webMAN, not as for vsh_menu.
 * This matters: gameInfo goes deep into paf, and on the 8 KB of stack
 * that is enough for the vsh_menu overlay, the console hangs on the very first poll.
 * webMAN gives the same call 48 KB. */
#define GOWITHME_THREAD_PRIO   0xA00
#define GOWITHME_THREAD_STACK  0x2000
#define GOWITHME_WORK_STACK    0xC000

/* The stop thread does nothing heavy, a small stack is enough for it. */
#define GOWITHME_STOP_STACK    0x2000

/* Wait for the XMB to come up: a notification that is too early will not show.
 * Ten seconds is enough: autoexec.bat loads the plugin after "wait xmb". */
#define GOWITHME_BOOT_DELAY_SEC 10

/* One cycle a minute: what is running, the heartbeat the server document asks
 * for every ~60 seconds, the status file, the open session's snapshot, the
 * config and, on the XMB, trophies. Nothing the plugin does on its own runs
 * more often (owner decision, 2026-12-15): a player sees no difference between
 * a session edge found in ten seconds or in sixty, while every disk write
 * during a game competes with it, an ISO game reading the same disk above all. */
#define GOWITHME_POLL_SEC 60

/* A closed session's notification is shown this long into the pause after the
 * cycle that closed it, once the game to XMB transition has drawn the XMB: ten
 * seconds are not always enough for it, and a toast that lands in the splash
 * is lost entirely. It is the one thing done between cycles, and it touches
 * neither the disk nor the network. */
#define GOWITHME_NOTIFY_DELAY_SEC 11

/* This constant is not in the SDK headers, vsh_menu defines it itself. */
#define GOWITHME_THREAD_NONE ((sys_ppu_thread_t)-1)

static sys_ppu_thread_t gowithme_tid = GOWITHME_THREAD_NONE;
static volatile int gowithme_running = 0;

/* Each thread sets its own as its last action. Needed so as not to
 * free the module's memory while code in it is still executing: join by itself
 * cannot be trusted if the tid has gone stale. */
static volatile int gowithme_thread_done = 0;
static volatile int gowithme_work_done = 0;

/* How long we wait for the exit confirmation before giving up and freeing
 * the memory anyway: hanging in unload forever is worse than taking the risk. */
#define GOWITHME_STOP_WAIT_SEC 5

/* Exiting the thread directly with a syscall, as vsh_menu does. */
static inline void _sys_ppu_thread_exit(uint64_t val)
{
	system_call_1(41, val);
}

static inline sys_prx_id_t prx_get_module_id_by_address(void *addr)
{
	system_call_1(461, (uint64_t)(uint32_t)addr);
	return (int32_t)p1;
}

/* The vsh export table lies at a fixed address inside the vsh.self process.
 * We walk it, find the module by name and the function by its NID. On the
 * workstation tests/loop_sim.c stands in for vsh, with a table of its own. */
#ifndef GOWITHME_SIM
static void *getNIDfunc(const char *vsh_module, uint32_t fnid)
{
	uint32_t table = (*(uint32_t *)0x1008C) + 0x984;

	while(*(uint32_t *)table)
	{
		uint32_t *export_stru_ptr = (uint32_t *)*(uint32_t *)table;
		const char *lib_name_ptr = (const char *)*(uint32_t *)((char *)export_stru_ptr + 0x10);

		/* We compare the whole name: wm_proxy does strncmp here by the length of the found
		 * name, and a shorter name may match someone else's module. */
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
#endif

/* Whether to show notifications. Set from the config; until it is read
 * we assume yes: a plugin that is silent by default looks like one that does not work. */
static int gowithme_popups = 1;

#include "lang.h"

/* Index of GetSystemLanguage in the xsettings method table (xsetting_0AF1F161);
 * the layout is from vsh/xregistry.h of webMAN MOD, as with xusers in account.h. */
#define GOWITHME_XSETTINGS_GET_LANGUAGE 10

/* Reads the system language, once at load. If something is not found, English
 * stays. */
static void gowithme_lang_read(void)
{
	void **(*xsettings)(void) = getNIDfunc("xsetting", 0x0AF1F161);
	if(!xsettings) return;

	void **iface = xsettings();
	if(!iface) return;

	int32_t (*GetSystemLanguage)(int32_t *) =
		(int32_t (*)(int32_t *))iface[GOWITHME_XSETTINGS_GET_LANGUAGE];
	if(!GetSystemLanguage) return;

	int32_t code = -1;
	GetSystemLanguage(&code);

	gowithme_lang_code = (int)code;
	gowithme_lang = gowithme_lang_of_xregistry((int)code);
}

#include "system.h"

/* Index of GetSystemNickname in the same table: two slots after GetSystemLanguage,
 * past SetSystemNickname. It takes the buffer and its size, and writes the length. */
#define GOWITHME_XSETTINGS_GET_NICKNAME 12

/* The size cellSysutil gives the name (CELL_SYSUTIL_SYSTEMPARAM_NICKNAME_SIZE). */
#define GOWITHME_NICKNAME_SIZE 128

/* Reads the console's name, once at load: a rename shows after the next start.
 * If something is not found, the heartbeat goes without the name. */
static void gowithme_name_read(void)
{
	/* Static, as in system.h: no memset from a stack initializer. The margin is for
	 * a terminator of our own, whatever the call leaves at the end. */
	static char raw[GOWITHME_NICKNAME_SIZE + 4];

	void **(*xsettings)(void) = getNIDfunc("xsetting", 0x0AF1F161);
	if(!xsettings) return;

	void **iface = xsettings();
	if(!iface) return;

	int32_t (*GetSystemNickname)(char *, int32_t *) =
		(int32_t (*)(char *, int32_t *))iface[GOWITHME_XSETTINGS_GET_NICKNAME];
	if(!GetSystemNickname) return;

	int32_t len = GOWITHME_NICKNAME_SIZE;
	raw[0] = 0;
	if(GetSystemNickname(raw, &len) != 0) return;

	raw[GOWITHME_NICKNAME_SIZE] = 0;
	gowithme_name_text(gowithme_sys_name, sizeof(gowithme_sys_name), raw);
}

#include "memory.h"
#include "game.h"

/* Whether the XMB is there at this very moment. Asked again right before
 * anything that must not meet a game: the requests of a cycle can take most of a
 * minute on a bad network, and a game may have started since the cycle looked. */
static int gowithme_on_xmb_now(void)
{
	gowithme_game_t game;

	return gowithme_get_game(&game) == GOWITHME_ON_XMB;
}

/* vshtask: a notification in the top right corner of the XMB. Never over a game:
 * the console would draw it there too, and some games stutter under it. */
static void show_msg(const char *msg)
{
	if(!gowithme_popups || !gowithme_on_xmb_now()) return;

	int (*vshtask_notify)(int, const char *) = getNIDfunc("vshtask", 0xA02D46E7);
	if(vshtask_notify) vshtask_notify(0, msg);
}

#include "account.h"
#include "session.h"
#include "status.h"
#include "upload.h"
#include "autostart.h"
#include "migrate.h"
#include "msg.h"
#include "trophy_upload.h"

/* Sleep in one-second slices, checking the flag.
 *
 * We must not sleep in one piece: unload waits for the plugin's thread to exit, and the thread
 * notices the flag only when it wakes up. A ten-second sleep turned
 * unloadprx into a ten-second pause inside vsh, and that is the best case. */
static void gowithme_sleep(unsigned seconds)
{
	for(unsigned i = 0; i < seconds && gowithme_running; i++) sys_timer_sleep(1);
}

/* ---------- what a cycle leaves to the next one ----------
 *
 * Every cycle runs in a thread of its own (gowithme_run), so nothing of it is
 * left on a stack. */

static gowithme_config_t  gowithme_cfg;
static gowithme_session_t gowithme_session;

/* There is a token to send with. */
static int gowithme_net_ready = 0;

/* The work of a start has been done (gowithme_begin). */
static int gowithme_begun = 0;

/* The first heartbeat goes with the start: the next is due a cycle from then. */
static int gowithme_heartbeat_due = 0;

/* Whether the cycle before this one found the XMB: it is drawn by now. */
static int gowithme_xmb_before = 0;

/* A deferred notification about a closed session: the text is ready, and it is
 * shown in the pause after the cycle, when the XMB is already drawn. */
static volatile int gowithme_notify_pending = 0;
static char gowithme_notify_msg[GOWITHME_MSG_MAX];

/* What was on the screen, whose profile was in and when: a raw tick. */
typedef struct
{
	gowithme_game_t game;
	int      screen;
	int      user;
	uint64_t tick;
} gowithme_look_t;

/* How many cycles in a row may end with their look at the screen. After five
 * minutes without a heartbeat the site takes a console for switched off. */
#define GOWITHME_LOOKS_LEFT 3

/* The last look the sessions have followed and, after it, those that wait: the ones
 * cycles ended with and the present cycle's, which are two in a cycle that starts
 * the plugin. */
#define GOWITHME_LOOKS (1 + GOWITHME_LOOKS_LEFT + 2)

static gowithme_look_t gowithme_looks[GOWITHME_LOOKS];
static unsigned gowithme_look_first = 0;
static unsigned gowithme_look_waiting = 0;

/* The nth of those that wait, from 1; 0 is the one before them. */
static gowithme_look_t *gowithme_look_at(unsigned n)
{
	return &gowithme_looks[(gowithme_look_first + n) % GOWITHME_LOOKS];
}

/* The latest one, whether it waits or not. */
static const gowithme_look_t *gowithme_look_now(void)
{
	return gowithme_look_at(gowithme_look_waiting);
}

/* Whether what a look found has started since the look before it. Something nameless
 * after a game counts too: only the look after it tells what that is. */
static int gowithme_look_new(const gowithme_look_t *look, const gowithme_look_t *before)
{
	if(look->screen == GOWITHME_ON_XMB) return 0;

	if(look->game.process && before->game.process)
	{
		if(look->game.process != before->game.process) return 1;
		if(look->screen == GOWITHME_IN_GAME) return 0;
	}

	return look->screen != before->screen || look->user != before->user ||
	       gowithme_strcmp(look->game.title_id, before->game.title_id) != 0;
}

/* Looks at the screen. Returns 0 when this cycle has to end with that.
 *
 * A game that was not there a cycle ago may still be loading: that is when vsh
 * has the least memory to spare (memory.h) and the game reads the disk the most.
 * So the cycle that finds one touches neither the disk nor the network: what it
 * saw waits, and the next one does the work of both, as of those moments. */
static int gowithme_look(void)
{
	const gowithme_look_t *before = gowithme_look_now();
	gowithme_look_t *look = gowithme_look_at(++gowithme_look_waiting);

	look->screen = gowithme_get_game(&look->game);
	look->user = gowithme_current_user_number();
	look->tick = gowithme_tick_raw();

	if(!gowithme_look_new(look, before) || gowithme_look_waiting > GOWITHME_LOOKS_LEFT) return 1;

	gowithme_xmb_before = 0;
	return 0;
}

/* Opens and closes sessions by the looks that wait. Returns 1 if it did. */
static int gowithme_follow_screen(void)
{
	int changed = 0;

	for(; gowithme_look_waiting; gowithme_look_waiting--)
	{
		gowithme_look_first = (gowithme_look_first + 1) % GOWITHME_LOOKS;

		const gowithme_look_t *look = gowithme_look_at(0), *next = gowithme_look_at(1);

		/* Something nameless between two looks at one game is that game loading its
		 * next part: the session goes on. */
		if(look->screen == GOWITHME_IN_UNKNOWN && gowithme_look_waiting > 1 &&
		   gowithme_session_is(&gowithme_session, &next->game, next->user)) continue;

		if(gowithme_session_update(&gowithme_session, &look->game, look->screen == GOWITHME_IN_GAME,
		                           look->user, look->tick, gowithme_cfg.account))
			changed = 1;
	}

	return changed;
}

/* Registering in the autostart happens on the very first successful server response, at whatever
 * moment it comes. Not only at startup: the network on the console may come up
 * later than the plugin, and the token may appear in the config after loading, and then
 * the single attempt at startup would not happen at all.
 *
 * One attempt per run. A 200 response means the plugin came up, the token is
 * right and the network is there; registering earlier than that is not allowed. After it the file
 * does not change under us: the line was either appended, or was already there, or we
 * deliberately left the file alone. There is no need to re-read it every minute.
 */
static int gowithme_autostart_pending = 1;

static void gowithme_autostart_try(int code)
{
	if(code != 200 || !gowithme_cfg.autostart || !gowithme_autostart_pending) return;

	if(gowithme_autostart_ensure()) show_msg(gowithme_msg_autostart());

	gowithme_autostart_pending = 0;
}

/* The first request with a token: at startup and when the token appeared or changed
 * on the fly. Its response brings the clock correction. We do not show success: the notification
 * before the request already said it. We show a refusal in words, because with it
 * a person will go to the settings or to support. */
static void gowithme_first_heartbeat(void)
{
	int code = gowithme_send_heartbeat(&gowithme_cfg, &gowithme_session);

	gowithme_autostart_try(code);

	/* A console that has been unlinked is told so in words of its own, and once. */
	if(code != 200 && !gowithme_unlinked)
	{
		char msg[GOWITHME_MSG_MAX];

		gowithme_msg_offline(msg, sizeof(msg), code);
		show_msg(msg);
	}
}

/* What is done once, in the first cycle that works. */
static void gowithme_begin(void)
{
	char account[GOWITHME_ACCOUNT_MAX];

	gowithme_session_init(&gowithme_session);

	/* Notification language, before the first notification (lang.h). */
	gowithme_lang_read();

	/* A plugin from before 1.1.0 is still in memory: we do not work next to it (migrate.h):
	 * we say what to do and leave the same way as on unload. */
	if(gowithme_legacy_loaded())
	{
		show_msg(gowithme_msg_legacy());
		gowithme_running = 0;
		return;
	}

	/* A config the installer was replacing when the power went (config.h): before
	 * the old names are looked at, or an old config would take its place. */
	gowithme_config_recover();

	/* Config and queue under the old names, before the first read (migrate.h). */
	gowithme_migrate_legacy();

	/* A queue replacement interrupted by a shutdown (queue.h). */
	gowithme_queue_recover();

	/* Firmware and payload, for the parentheses next to the console on the site (system.h). */
	gowithme_system_read();

	/* The console's name, next to them (system.h). */
	gowithme_name_read();

	/* Anonymous console identifier, for the heartbeat (console_id.h). */
	gowithme_console_id_read();

	gowithme_net_ready = gowithme_config_load(&gowithme_cfg);
	gowithme_popups = gowithme_cfg.popups;
	gowithme_unlinked_load(gowithme_cfg.token);

	/* What earlier runs already sent for this token (trophy_cache.h). */
	gowithme_trophy_store_load(gowithme_cfg.token);

	/* The profile name is determined at the start of every session, not once.
	 * Here only for the load notification: whom the plugin sees as current
	 * at this second. Further on in the code this snapshot does not diverge: status
	 * re-reads the name itself every cycle (see status.h). */
	if(gowithme_cfg.account[0]) gowithme_copy_str(account, sizeof(account), gowithme_cfg.account);
	else gowithme_account_detect(account, sizeof(account));

	if(!gowithme_unlinked)
	{
		char msg[GOWITHME_MSG_MAX];

		gowithme_msg_started(msg, sizeof(msg), gowithme_net_ready, account);
		show_msg(msg);
	}

	/* Start moment in the status: it shows whether the plugin survived a console
	 * reboot and when it was last brought up. The tick is raw: status.h
	 * adds the correction on output, when it is learned. */
	gowithme_status.started_tick = gowithme_tick_raw();

	/* The response to this request brings the clock correction, which the session an earlier
	 * run left has to be dated by (upload.h). */
	if(gowithme_net_ready) gowithme_first_heartbeat();

	/* The previous run may have ended in the middle of a game: the console was switched off without
	 * exiting to the XMB. Its session lies in a snapshot (checkpoint.h) and goes into the
	 * queue here: after the heartbeat, so that the clock correction is already there, and before the
	 * cycle in which the first snapshot of the new run would overwrite it. */
	if(gowithme_checkpoint_recover())
	{
		int code = 0;
		int outcome = GOWITHME_REPLY_UNKNOWN;
		uint32_t total = 0;

		if(gowithme_net_ready && gowithme_running && !gowithme_unlinked)
		{
			code = gowithme_upload_sessions(&gowithme_cfg, &outcome, &total);
			if(code == 200 && gowithme_queue_size()) code = 0;
		}

		/* The same notification as on quitting a game, only after the console
		 * comes back on: the player switched it off from the game and saw none. */
		if(gowithme_recovered.valid && !gowithme_unlinked)
		{
			if(code == 200 && outcome == GOWITHME_REPLY_REFUSED) code = GOWITHME_MSG_REFUSED;

			/* A session the server already had was sent before the console went
			 * off, and its notification was shown then. */
			if(!(code == 200 && (outcome == GOWITHME_REPLY_NOT_GAME || outcome == GOWITHME_REPLY_DUPLICATE)))
			{
				gowithme_msg_session(gowithme_notify_msg, sizeof(gowithme_notify_msg),
				                     gowithme_recovered.title, gowithme_recovered.seconds,
				                     total, gowithme_net_ready, code);
				gowithme_notify_pending = 1;
			}
		}
	}
}

/* How many trophy sets go in one cycle at most, and how many seconds after the
 * first another may still begin. A newly linked console has all of its history
 * to send, and at one set a minute thirty games would take half an hour on the
 * XMB. A set is a second or two; the second limit is for a slow network, where a
 * cycle has to stay a cycle. */
#define GOWITHME_TROPHY_SETS 6
#define GOWITHME_TROPHY_SEC  20

/* Trophies are checked every cycle, but only on the XMB. During a game the
 * system has just written TROPUSR.DAT and shows its own popup, and reading the
 * file and sending it at that moment compete with the game. A set changed in a
 * game stays changed by (size, mtime) and, being news, goes out first after
 * quitting, ahead of a newly linked console's history (trophy_pick.h). A round
 * over unchanged sets is one cellFsStat per set. The screen is looked at again
 * before each set that goes, and a game still loading is not the XMB (game.h). */
static void gowithme_trophies(void)
{
	const uint32_t changes = gowithme_trophy_cache.changes;
	const uint64_t began = gowithme_tick_raw();

	/* A closed session's notification is due soon after this cycle: it does not
	 * wait for the history. */
	const int limit = gowithme_notify_pending ? 1 : GOWITHME_TROPHY_SETS;

	for(int sets = 0; sets < limit && gowithme_running && gowithme_on_xmb_now(); sets++)
	{
		if(!gowithme_trophy_scan(&gowithme_cfg)) break;

		/* A clock set back meanwhile makes this huge, and ends the round too. */
		if(gowithme_tick_raw() - began > GOWITHME_TROPHY_SEC * GOWITHME_USEC_PER_SEC) break;
	}

	/* Once for all of them. Marks lost with the power only send their sets again. */
	if(gowithme_trophy_cache.changes != changes) gowithme_trophy_store_save(gowithme_cfg.token);
}

/* One cycle. */
static void gowithme_cycle(void)
{
	int heartbeat_sent = 0;

	gowithme_clock_fresh = 0;

	if(!gowithme_look()) return;

	if(!gowithme_begun)
	{
		gowithme_begin();
		gowithme_begun = 1;

		/* Its requests may have taken most of a minute: what is on now? */
		if(!gowithme_running || !gowithme_look()) return;
	}

	const int on_xmb = gowithme_look_now()->screen == GOWITHME_ON_XMB;

	if(gowithme_follow_screen())
	{
		int code = 0;
		int outcome = GOWITHME_REPLY_UNKNOWN;
		uint32_t total = 0;

		if(gowithme_net_ready && gowithme_running && !gowithme_unlinked)
		{
			/* The heartbeat goes first: the site learns of the change, and the answer
			 * brings what the session is dated by (upload.h), or the reason why it
			 * has to wait. */
			const int asked = gowithme_send_heartbeat(&gowithme_cfg, &gowithme_session);
			heartbeat_sent = 1;

			/* The closed session is already in the queue: we send at once. The response
			 * brings the game total for the notification. */
			if(!gowithme_unlinked) code = gowithme_upload_sessions(&gowithme_cfg, &outcome, &total);
			if(!code && asked != 200) code = asked;

			/* "Sent" only if the queue is empty after that.
			 * The batch is limited to four kilobytes (upload.h), and with
			 * offline accumulation the session just closed might not
			 * have fit in it: a 200 code is then about other records. */
			if(code == 200 && gowithme_queue_size()) code = 0;
		}

		/* The notification is not shown here but left to the pause after
		 * this cycle: showing at the moment a session closes loses the
		 * race with the black splash of the game to XMB transition, and the toast vanishes
		 * unnoticed.
		 *
		 * That something changed must not be used for showing, it is also true
		 * at game start; the closed flag is set by the session itself (session.h). */
		if(gowithme_last_closed.valid)
		{
			/* A 200 response is not yet "recorded": the server may not have
			 * taken this session (reply.h). A utility that it does not count as a game
			 * we see off silently: there is nothing to say about it. */
			if(code == 200 && outcome == GOWITHME_REPLY_REFUSED) code = GOWITHME_MSG_REFUSED;

			if(!gowithme_unlinked && !(code == 200 && outcome == GOWITHME_REPLY_NOT_GAME))
			{
				gowithme_msg_session(gowithme_notify_msg, sizeof(gowithme_notify_msg),
				                gowithme_last_closed.title, gowithme_last_closed.seconds,
				                total, gowithme_net_ready, code);
				gowithme_notify_pending = 1;
			}

			gowithme_last_closed.valid = 0;
		}
	}

	/* The heartbeat once a cycle, unless a game change has just sent one. */
	if(gowithme_net_ready && gowithme_running && gowithme_heartbeat_due && !heartbeat_sent &&
	   gowithme_unlinked_may_ask())
	{
		gowithme_autostart_try(gowithme_send_heartbeat(&gowithme_cfg, &gowithme_session));

		/* The queue may not have gone earlier because of the network: we try again. */
		if(!gowithme_unlinked && gowithme_queue_size()) gowithme_upload_sessions(&gowithme_cfg, NULL, NULL);
	}

	if(gowithme_net_ready && on_xmb && !gowithme_unlinked) gowithme_trophies();

	/* The one notification of a console that has been unlinked, on an XMB that is
	 * drawn (below). With notifications off it waits for them to be on. */
	if(gowithme_unlinked && !gowithme_unlinked_told && gowithme_popups && on_xmb &&
	   gowithme_xmb_before && gowithme_on_xmb_now())
	{
		show_msg(gowithme_msg_unlinked());
		gowithme_unlinked_tell(gowithme_cfg.token);
	}

	/* Everything earned has gone: one notification for all of it, and only
	 * for trophies the site had not seen. On an XMB that has been there for a
	 * cycle: one a game has just left may still be drawing, and a toast shown
	 * then is lost. Never together with a session's notification: then a
	 * cycle later. Never over a game that has just started: the count waits
	 * for the next XMB. */
	if(gowithme_trophy_settled && gowithme_trophy_new && on_xmb && gowithme_xmb_before &&
	   !gowithme_notify_pending && gowithme_on_xmb_now())
	{
		char msg[GOWITHME_MSG_MAX];
		gowithme_msg_trophies_new(msg, sizeof(msg), gowithme_trophy_new);
		show_msg(msg);
		gowithme_trophy_new = 0;
	}

	/* The status is written every cycle, offline too: without a token it is the
	 * only way to tell that the plugin came up at all. The
	 * updated field is the sign of life. */
	gowithme_status_write(&gowithme_cfg, &gowithme_session, gowithme_net_ready);

	/* A snapshot of the open session, in the same cycle as the status: the loss on
	 * a shutdown in the middle of a game is no more than one cycle, a minute. Offline too:
	 * the queue piles up offline as well. */
	gowithme_session_checkpoint(&gowithme_session);

	/* The config is re-read every cycle: the token is entered after the
	 * plugin loads, and a new binding replaces it with another, and
	 * neither should require a console reboot. Only a different token from the whole file
	 * changes the rest (config.h). */
	const int adopted = gowithme_running && gowithme_config_refresh(&gowithme_cfg);

	/* Notifications follow the file on the fly: the installer's Settings
	 * switches them (config.h). */
	gowithme_popups = gowithme_cfg.popups;

	if(adopted)
	{
		gowithme_net_ready = 1;
		gowithme_unlinked_load(gowithme_cfg.token);
		show_msg(gowithme_msg_token_found());

		/* With a new token the server may see a different device: trophies
		 * go to it again (trophy_upload.h), and the site learns of the
		 * console at once. */
		gowithme_trophy_restart(gowithme_cfg.token);
		gowithme_first_heartbeat();
	}

	gowithme_heartbeat_due = 1;
	gowithme_xmb_before = on_xmb;
}

enum { GOWITHME_WORK_CYCLE, GOWITHME_WORK_NOTIFY };

static void gowithme_work_thread(uint64_t work)
{
	if(work == GOWITHME_WORK_CYCLE) gowithme_cycle();
	else show_msg(gowithme_notify_msg);

	gowithme_work_done = 1;
	sys_ppu_thread_exit(0);
}

/* Does one piece of work in a thread of its own and waits for its end. If there is
 * no memory for it the work is left out: what a cycle has not done the next one does,
 * from what it finds then. */
static void gowithme_run(uint64_t work)
{
	sys_ppu_thread_t tid;
	uint64_t exit_code;

	if(!gowithme_memory_enough()) return;

	gowithme_work_done = 0;
	if(sys_ppu_thread_create(&tid, gowithme_work_thread, work, GOWITHME_THREAD_PRIO,
	                         GOWITHME_WORK_STACK, 1, GOWITHME_WORK_THREAD_NAME) != 0)
		return;

	sys_ppu_thread_join(tid, &exit_code);
	while(!gowithme_work_done) sys_timer_sleep(1);
}

/* The thread that stays: a cycle, then the rest of its minute.
 *
 * A session's notification waits in that minute for the XMB to be drawn. If a game
 * is running by then (started in these seconds, or the very game whose start closed
 * the session), the player has moved on: over that game the notification would only
 * get in the way, and after it it would be stale, so it is dropped. */
static void gowithme_thread(uint64_t arg)
{
	(void)arg;

	gowithme_sleep(GOWITHME_BOOT_DELAY_SEC);

	while(gowithme_running)
	{
		unsigned left = GOWITHME_POLL_SEC;

		gowithme_run(GOWITHME_WORK_CYCLE);

		if(gowithme_notify_pending)
		{
			gowithme_sleep(GOWITHME_NOTIFY_DELAY_SEC);
			left -= GOWITHME_NOTIFY_DELAY_SEC;

			if(gowithme_running) gowithme_run(GOWITHME_WORK_NOTIFY);
			gowithme_notify_pending = 0;
		}

		gowithme_sleep(left);
	}

	gowithme_thread_done = 1;
	sys_ppu_thread_exit(0);
}

/* Tells the plugin's thread to leave and waits until it has. */
static void gowithme_stop_wait(void)
{
	gowithme_running = 0;

	uint64_t exit_code;
	if(gowithme_tid != GOWITHME_THREAD_NONE) sys_ppu_thread_join(gowithme_tid, &exit_code);

	/* Join may have returned on a stale tid too. We wait for confirmation from the
	 * thread itself, but not forever: a hung unload hangs vsh as reliably
	 * as everything else. */
	for(int i = 0; i < GOWITHME_STOP_WAIT_SEC && !gowithme_thread_done; i++)
		sys_timer_sleep(1);
}

static void gowithme_stop_thread(uint64_t arg)
{
	(void)arg;

	gowithme_stop_wait();
	sys_ppu_thread_exit(0);
}

/* Freeing the module's memory before unload. */
static void finalize_module(void)
{
	uint64_t meminfo[5];

	sys_prx_id_t prx = prx_get_module_id_by_address(finalize_module);

	meminfo[0] = 0x28;
	meminfo[1] = 2;
	meminfo[3] = 0;

	system_call_3(482, prx, 0, (uint64_t)(uint32_t)meminfo);
}

/* PS3HEN runs this in a thread with 4 KB of stack: it makes the plugin's own
 * thread and does nothing else. */
int gowithme_start(uint64_t arg)
{
	gowithme_running = 1;

	sys_ppu_thread_create(&gowithme_tid, gowithme_thread, arg,
	                      GOWITHME_THREAD_PRIO, GOWITHME_THREAD_STACK, 1, GOWITHME_THREAD_NAME);

	/* Required: this thread must end by itself, or vsh locks up solid. */
	_sys_ppu_thread_exit(0);
	return SYS_PRX_RESIDENT;
}

int gowithme_stop(void)
{
	sys_ppu_thread_t t;
	uint64_t exit_code;

	/* Without memory for one more thread the wait is done here: freeing the module
	 * under its running thread would take vsh down. */
	if(sys_ppu_thread_create(&t, gowithme_stop_thread, 0,
	                         0, GOWITHME_STOP_STACK, 1, GOWITHME_STOP_THREAD_NAME) == 0)
		sys_ppu_thread_join(t, &exit_code);
	else
		gowithme_stop_wait();

	/* Between the thread's sys_ppu_thread_exit and the actual freeing of
	 * its stack a non-zero time passes, and finalize_module gives back the module's
	 * memory, together with code that is still finishing execution at that moment.
	 * A second's pause is cheap, debugging a hung XMB is expensive. */
	sys_timer_sleep(1);

	finalize_module();

	_sys_ppu_thread_exit(0);
	return SYS_PRX_STOP_OK;
}
