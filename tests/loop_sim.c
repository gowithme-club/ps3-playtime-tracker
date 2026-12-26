/* The whole plugin on the workstation.
 *
 * plugin/main.c is compiled as it is, and this file plays the console around
 * it: the disk, the clock, the network, vsh (which game runs, which profile is
 * in, the notifications) and the server. Time is the simulator's own: a sleep
 * moves the clock and nothing waits, so an evening of play runs in a moment.
 *
 * Each start of the console is a child process, so the plugin begins with
 * nothing in memory, as on a console; the disk and the server sit in memory the
 * children share, and so outlive a switch-off.
 *
 * It is here for what no single header's test can see: that a session and a
 * trophy reach the server when the console is switched off from the game, that
 * nothing touches the trophy files while a game runs, that the plugin works
 * once a minute and no more often, and that a power cut at any disk write
 * loses nothing. In every story, a run ends at once with a failure if the plugin
 * shows a notification over a game or begins any work with the disk or the
 * network in a game's first minute.
 *
 *   make test
 */

#define GOWITHME_SIM 1

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <pthread.h>
#include <sys/time.h>

#include <cell/cell_fs.h>
#include <cell/rtc.h>
#include <sys/syscall.h>
#include <sys/memory.h>
#include <sys/ppu_thread.h>
#include <sys/timer.h>

/* ---------- the world: what outlives a start of the console ---------- */

#define FILES_MAX 420
#define FILE_MAX  (24 * 1024)
#define LOG_MAX   (1024 * 1024)
#define KNOWN_MAX 8192
#define BUSY_MAX  32768

/* Seconds from 0001-01-01, where a console tick starts, to 1970-01-01. */
#define EPOCH_SEC 62135596800LL

typedef struct
{
	char     path[128];
	int      used;
	int64_t  mtime;
	uint32_t size;
	uint8_t  data[FILE_MAX];
} file_t;

/* SERVER_ROUTER: the internet is down, and the router answers any request with
 * a page of its own, with a clock that has not been set since it came on.
 * SERVER_GATEWAY: what stands in front of the server says it cannot reach it.
 * SERVER_UNLINKED: the console was taken off on the site; it knows only "another-token". */
enum { SERVER_OK, SERVER_DOWN, SERVER_ERROR, SERVER_ROUTER, SERVER_GATEWAY, SERVER_UNLINKED };

typedef struct
{
	int64_t now;                 /* the true time, seconds since 1970 */
	uint32_t now_us;             /* its microseconds: they stand still, and change overnight */
	int64_t skew;                /* the console's clock minus the true time */
	uint32_t skew_us;            /* and the microseconds of that */

	char game_id[10];            /* what runs; empty: the XMB */
	char game_title[64];
	int  loading;                /* a game is on its way: no XMB, and vsh does not name it yet */
	uint32_t process;            /* the process it runs in, as vsh gives it: 0 until it has one */
	uint32_t processes;          /* how many there have been */
	int  no_process;             /* vsh does not give it */
	int64_t started;             /* since when this program has been on the screen */
	int  crowded;                /* more games start one after another than the plugin waits for */
	int  user;                   /* the profile that is in */
	uint32_t free_memory;        /* what vsh has left, KB */
	int  no_threads;             /* the system does not give a thread */

	int  disk_full;              /* nothing more can be written */

	/* A bad place on the disk: reads of this set's file from here on fail. */
	char     bad_set[20];
	uint32_t bad_from;
	char     shut[64];           /* a file that is there and does not open for reading */

	/* The server. */
	int  server;
	int  slow;                   /* seconds it takes to reach it, one if not set */
	int  resync;                 /* it asks for every trophy set again */
	int  cut_when_taken;         /* the power goes as it takes a session: the answer is lost */
	char refused[20];            /* a trophy set it answers 400 to */
	struct { char account[32]; char set[20]; uint32_t id; } known[KNOWN_MAX];
	uint32_t known_count;
	char     seeded[8][32];      /* accounts whose first trophies have come */
	uint32_t seeded_count;
	struct { char title[10]; char started[24]; uint32_t seconds; } taken[256];
	uint32_t taken_count;

	/* A power cut: the console dies at this disk change, counted from the start. */
	uint32_t dies_at;
	uint32_t changes;

	/* Every second in which the plugin touched the disk or the network. */
	int64_t  busy[BUSY_MAX];
	uint32_t busy_count;

	uint32_t log_len;
	char     log[LOG_MAX];

	file_t   files[FILES_MAX];
} world_t;

static world_t *W;

static const char *where(void) { return W->loading ? "loading" : W->game_id[0] ? W->game_id : "xmb"; }

/* One line of what happened: the time, then the text. The checks read these. */
static void note(const char *fmt, ...)
{
	va_list args;
	char text[512];

	va_start(args, fmt);
	vsnprintf(text, sizeof(text), fmt, args);
	va_end(args);

	int n = snprintf(W->log + W->log_len, LOG_MAX - W->log_len, "%lld %s\n", (long long)W->now, text);
	if(n > 0 && W->log_len + (uint32_t)n < LOG_MAX) W->log_len += (uint32_t)n;
}

/* When the plugin's present work began (sys_ppu_thread_create below). */
static int64_t work_began;

/* Something the plugin never does: the run ends with it. */
static void broken(const char *what, int status) { note("%s", what); _exit(status); }

static void busy(void)
{
	if(W->started && !W->crowded && work_began > W->started && W->now - W->started < 60) broken("BUSY IN A GAME'S FIRST MINUTE", 6);

	if(W->busy_count && W->busy[W->busy_count - 1] == W->now) return;
	if(W->busy_count < BUSY_MAX) W->busy[W->busy_count++] = W->now;
}

static int64_t console_now(void) { return W->now + W->skew; }

static void run_events(void);

/* Time passes: the clock moves a second at a time and the script's events fire. */
static void pass(unsigned seconds)
{
	while(seconds--)
	{
		W->now++;
		run_events();
	}
}

/* ---------- the SDK: sleep, threads, memory, system calls ---------- */

int sys_timer_sleep(unsigned seconds) { pass(seconds); return 0; }

/* Whether the thread that does the plugin's work is alive, and what it runs. */
static int working;
static void (*work_entry)(uint64_t);
static uint64_t work_arg;

static void *work_run(void *unused)
{
	(void)unused;
	work_entry(work_arg);
	broken("RETURNED", 5);  /* a console's thread must not */
	return NULL;
}

/* The work runs from its start to its end right here, on a stack that is unmapped
 * after it, as on a console: a pointer into it that outlives it ends the run. The
 * stack is bigger than the console's, for the workstation's library. */
int sys_ppu_thread_create(sys_ppu_thread_t *id, void (*entry)(uint64_t), uint64_t arg,
                          int prio, uint32_t stack, uint64_t flags, const char *name)
{
	const size_t size = 1024 * 1024;
	pthread_attr_t attr;
	pthread_t thread;

	(void)prio; (void)flags; (void)name;
	if(W->no_threads || W->free_memory < stack / 1024) { note("NO THREAD"); return -1; }

	void *memory = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
	if(memory == MAP_FAILED) { fprintf(stderr, "no stack for the work\n"); _exit(2); }

	work_entry = entry;
	work_arg = arg;
	work_began = W->now;
	working = 1;
	W->free_memory -= stack / 1024;

	pthread_attr_init(&attr);
	pthread_attr_setstack(&attr, memory, size);
	if(pthread_create(&thread, &attr, work_run, NULL) != 0) { fprintf(stderr, "no thread for the work\n"); _exit(2); }
	pthread_attr_destroy(&attr);
	pthread_join(thread, NULL);
	munmap(memory, size);

	W->free_memory += stack / 1024;
	working = 0;
	*id = 2;
	return 0;
}

int sys_ppu_thread_join(sys_ppu_thread_t id, uint64_t *exit_code) { (void)id; (void)exit_code; return 0; }

/* The end of the work, or of the plugin, which has left on its own. */
void sys_ppu_thread_exit(uint64_t exit_code)
{
	(void)exit_code;
	if(working) pthread_exit(NULL);
	note("LEFT");
	_exit(0);
}

int sys_memory_get_user_memory_size(sys_memory_info_t *info)
{
	info->total_user_memory = 18 * 1024 * 1024;
	info->available_user_memory = (size_t)W->free_memory * 1024;
	return 0;
}

/* No Cobra, no firmware answer, no console id, no plugin from before 1.1.0. */
uint64_t sim_syscall(int number) { (void)number; return (uint64_t)-1; }

/* ---------- the SDK: the clock ---------- */

int cellRtcGetCurrentTick(CellRtcTick *tick)
{
	tick->tick = (uint64_t)(console_now() + EPOCH_SEC) * 1000000ULL + W->now_us + W->skew_us;
	return 0;
}

int cellRtcSetTick(CellRtcDateTime *date, const CellRtcTick *tick)
{
	time_t seconds = (time_t)((int64_t)(tick->tick / 1000000ULL) - EPOCH_SEC);
	struct tm t;

	gmtime_r(&seconds, &t);
	date->year = (unsigned short)(t.tm_year + 1900);
	date->month = (unsigned short)(t.tm_mon + 1);
	date->day = (unsigned short)t.tm_mday;
	date->hour = (unsigned short)t.tm_hour;
	date->minute = (unsigned short)t.tm_min;
	date->second = (unsigned short)t.tm_sec;
	date->microsecond = (unsigned int)(tick->tick % 1000000ULL);
	return 0;
}

int cellRtcGetTick(const CellRtcDateTime *date, CellRtcTick *tick)
{
	struct tm t;

	memset(&t, 0, sizeof(t));
	t.tm_year = date->year - 1900;
	t.tm_mon = date->month - 1;
	t.tm_mday = date->day;
	t.tm_hour = date->hour;
	t.tm_min = date->minute;
	t.tm_sec = date->second;

	tick->tick = (uint64_t)((int64_t)timegm(&t) + EPOCH_SEC) * 1000000ULL + date->microsecond;
	return 0;
}

/* ---------- the SDK: the disk ---------- */

#define NO_ENTRY 0x80010006
#define IO_ERROR 0x8001002B

static file_t *file_find(const char *path)
{
	for(int i = 0; i < FILES_MAX; i++)
		if(W->files[i].used && strcmp(W->files[i].path, path) == 0) return &W->files[i];
	return NULL;
}

static file_t *file_make(const char *path)
{
	file_t *f = file_find(path);
	if(f) return f;

	for(int i = 0; i < FILES_MAX; i++)
	{
		f = &W->files[i];
		if(f->used) continue;

		snprintf(f->path, sizeof(f->path), "%s", path);
		f->used = 1;
		f->size = 0;
		f->mtime = console_now();
		return f;
	}

	fprintf(stderr, "the simulator's disk is full: %s\n", path);
	exit(2);
}

/* Something on the disk is about to change: the moment a power cut is set for. */
static void disk_change(void)
{
	busy();
	W->changes++;
	if(W->dies_at && W->changes == W->dies_at) { note("POWER CUT"); _exit(0); }
}

typedef struct { int open; file_t *file; uint32_t pos; int flags; char dir[128]; int next; } handle_t;
static handle_t handles[16];

static int handle_new(void)
{
	for(int i = 3; i < 16; i++) if(!handles[i].open) { memset(&handles[i], 0, sizeof(handles[i])); handles[i].open = 1; return i; }
	fprintf(stderr, "the plugin leaks file handles\n");
	exit(2);
}

/* The trophy set a path lies in, for the note about a read of it. */
static const char *set_of(const char *path)
{
	static char set[20];
	const char *at = strstr(path, "/trophy/");

	if(!at) return NULL;
	snprintf(set, sizeof(set), "%.12s", at + 8);
	return set;
}

int cellFsOpen(const char *path, int flags, int *fd, const void *arg, uint64_t size)
{
	(void)arg; (void)size;
	file_t *f = file_find(path);

	busy();

	if(flags & (CELL_FS_O_CREAT | CELL_FS_O_TRUNC | CELL_FS_O_APPEND | CELL_FS_O_WRONLY))
	{
		if(!f && !(flags & CELL_FS_O_CREAT)) return (int)NO_ENTRY;

		disk_change();
		f = file_make(path);
		if(flags & CELL_FS_O_TRUNC) { f->size = 0; f->mtime = console_now(); }
	}
	else if(!f) return (int)NO_ENTRY;
	else if(strcmp(path, W->shut) == 0) return (int)IO_ERROR;
	else if(set_of(path)) note("READ %s at=%s", set_of(path), where());

	int h = handle_new();
	handles[h].file = f;
	handles[h].flags = flags;
	*fd = h;
	return CELL_FS_SUCCEEDED;
}

int cellFsRead(int fd, void *buf, uint64_t size, uint64_t *got)
{
	handle_t *h = &handles[fd];
	uint64_t left = h->pos < h->file->size ? h->file->size - h->pos : 0;

	busy();
	if(W->bad_set[0] && h->pos >= W->bad_from && strstr(h->file->path, W->bad_set)) return (int)IO_ERROR;
	if(size > left) size = left;
	memcpy(buf, h->file->data + h->pos, (size_t)size);
	h->pos += (uint32_t)size;
	if(got) *got = size;
	return CELL_FS_SUCCEEDED;
}

int cellFsWrite(int fd, const void *buf, uint64_t size, uint64_t *put)
{
	handle_t *h = &handles[fd];

	disk_change();
	if(W->disk_full) { if(put) *put = 0; return (int)IO_ERROR; }
	if(h->flags & CELL_FS_O_APPEND) h->pos = h->file->size;
	if(h->pos + size > FILE_MAX) { fprintf(stderr, "a file outgrew the simulator: %s\n", h->file->path); exit(2); }

	memcpy(h->file->data + h->pos, buf, (size_t)size);
	h->pos += (uint32_t)size;
	if(h->pos > h->file->size) h->file->size = h->pos;
	h->file->mtime = console_now();
	if(put) *put = size;
	return CELL_FS_SUCCEEDED;
}

int cellFsLseek(int fd, int64_t offset, int whence, uint64_t *pos)
{
	(void)whence;
	handles[fd].pos = (uint32_t)offset;
	if(pos) *pos = (uint64_t)offset;
	return CELL_FS_SUCCEEDED;
}

int cellFsClose(int fd) { handles[fd].open = 0; return CELL_FS_SUCCEEDED; }

/* A directory is there when something lies in it. */
static int dir_exists(const char *path)
{
	size_t n = strlen(path);

	for(int i = 0; i < FILES_MAX; i++)
		if(W->files[i].used && strncmp(W->files[i].path, path, n) == 0 && W->files[i].path[n] == '/') return 1;
	return 0;
}

int cellFsStat(const char *path, CellFsStat *st)
{
	file_t *f = file_find(path);

	busy();
	memset(st, 0, sizeof(*st));
	if(f) { st->st_size = f->size; st->st_mtime = f->mtime; return CELL_FS_SUCCEEDED; }
	return dir_exists(path) ? CELL_FS_SUCCEEDED : (int)NO_ENTRY;
}

int cellFsUnlink(const char *path)
{
	file_t *f = file_find(path);

	if(!f) return (int)NO_ENTRY;
	disk_change();
	f->used = 0;
	return CELL_FS_SUCCEEDED;
}

int cellFsRename(const char *from, const char *to)
{
	file_t *f = file_find(from);
	file_t *over = file_find(to);

	if(!f) return (int)NO_ENTRY;
	disk_change();
	if(over) over->used = 0;
	snprintf(f->path, sizeof(f->path), "%s", to);
	return CELL_FS_SUCCEEDED;
}

int cellFsMkdir(const char *path, int mode) { (void)path; (void)mode; return CELL_FS_SUCCEEDED; }

int cellFsOpendir(const char *path, int *fd)
{
	busy();
	if(!dir_exists(path)) return (int)NO_ENTRY;

	int h = handle_new();
	snprintf(handles[h].dir, sizeof(handles[h].dir), "%s/", path);
	*fd = h;
	return CELL_FS_SUCCEEDED;
}

/* The next name right under the directory, each once, in the order they came. */
int cellFsReaddir(int fd, CellFsDirent *entry, uint64_t *got)
{
	handle_t *h = &handles[fd];
	size_t n = strlen(h->dir);

	*got = 0;
	for(; h->next < FILES_MAX; h->next++)
	{
		file_t *f = &W->files[h->next];
		if(!f->used || strncmp(f->path, h->dir, n) != 0) continue;

		size_t len = strcspn(f->path + n, "/");
		int seen = 0;

		for(int i = 0; i < h->next && !seen; i++)
			seen = W->files[i].used && strncmp(W->files[i].path, f->path, n + len) == 0 &&
			       (W->files[i].path[n + len] == '/' || W->files[i].path[n + len] == 0);
		if(seen) continue;

		snprintf(entry->d_name, sizeof(entry->d_name), "%.*s", (int)len, f->path + n);
		entry->d_namlen = (uint8_t)len;
		h->next++;
		*got = 1;
		return CELL_FS_SUCCEEDED;
	}
	return CELL_FS_SUCCEEDED;
}

int cellFsClosedir(int fd) { handles[fd].open = 0; return CELL_FS_SUCCEEDED; }

/* ---------- the server ---------- */

/* The text after "key":" up to the closing quote; NULL when the key is not there. */
static const char *json_text(const char *from, const char *key, char *out, size_t size)
{
	char find[48];
	snprintf(find, sizeof(find), "\"%s\":\"", key);

	const char *p = from ? strstr(from, find) : NULL;
	out[0] = 0;
	if(!p) return NULL;

	p += strlen(find);
	size_t n = strcspn(p, "\"");
	snprintf(out, size, "%.*s", (int)n, p);
	return p + n;
}

static long json_number(const char *from, const char *key)
{
	char find[48];
	snprintf(find, sizeof(find), "\"%s\":", key);

	const char *p = strstr(from, find);
	return p ? atol(p + strlen(find)) : -1;
}

/* "2026-12-20T10:00:00Z" as seconds since 1970. */
static int64_t iso_seconds(const char *text)
{
	struct tm t;

	memset(&t, 0, sizeof(t));
	if(sscanf(text, "%d-%d-%dT%d:%d:%d", &t.tm_year, &t.tm_mon, &t.tm_mday, &t.tm_hour, &t.tm_min, &t.tm_sec) != 6) return 0;
	t.tm_year -= 1900;
	t.tm_mon--;
	return (int64_t)timegm(&t);
}

static char   reply[8192];
static size_t reply_len, reply_at;

/* A response as production sends one: the date first, a kilobyte of headers,
 * the body in chunks. */
static void respond(int code, const char *json)
{
	char date[64];
	time_t seconds = (time_t)W->now;
	struct tm t;

	gmtime_r(&seconds, &t);
	strftime(date, sizeof(date), "%a, %d %b %Y %H:%M:%S GMT", &t);

	reply_len = (size_t)snprintf(reply, sizeof(reply),
		"HTTP/1.1 %d %s\r\n"
		"Date: %s\r\n"
		"Content-Type: application/json; charset=utf-8\r\n"
		"Transfer-Encoding: chunked\r\n"
		"Connection: close\r\n"
		"Cache-Control: no-store\r\n"
		"X-Content-Type-Options: nosniff\r\n"
		"Referrer-Policy: same-origin\r\n"
		"Permissions-Policy: camera=(), microphone=(), geolocation=()\r\n"
		"Strict-Transport-Security: max-age=31536000; includeSubDomains\r\n"
		"Content-Security-Policy: default-src 'self'; img-src 'self' data: https:; style-src 'self' 'unsafe-inline'; frame-ancestors 'none'; base-uri 'self'\r\n"
		"Report-To: {\"group\":\"edge\",\"max_age\":604800,\"endpoints\":[{\"url\":\"https://reports.example/report/v4?s=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\"}]}\r\n"
		"NEL: {\"report_to\":\"edge\",\"success_fraction\":0.0,\"max_age\":604800}\r\n"
		"Server-Timing: edge;dur=12, origin;dur=31, cache;desc=\"dynamic\", protocol;desc=\"HTTP/1.1\", worker;dur=3\r\n"
		"Alt-Svc: h3=\":443\"; ma=86400\r\n"
		"Vary: Accept-Encoding\r\n"
		"X-Request-Id: 0123456789abcdef0123456789abcdef-SIM\r\n"
		"Server: edge\r\n"
		"\r\n"
		"%zx\r\n%s\r\n0\r\n\r\n",
		code, code == 200 ? "OK" : "Error", date, strlen(json), json);
	reply_at = 0;
}

static void serve_heartbeat(const char *body)
{
	const char *current = strstr(body, "\"current\":[");
	char game[16], since[24], json[256];

	json_text(current, "titleId", game, sizeof(game));
	json_text(current, "startedAt", since, sizeof(since));
	note("HEARTBEAT %s since=%s", game[0] ? game : "xmb", since);

	snprintf(json, sizeof(json),
		"{\"sessionsWatermark\":\"2026-01-01T00:00:00.000Z\",\"resyncTrophies\":%s,"
		"\"profile\":{\"name\":\"skyrunner\"},\"latestVersion\":\"1.4.0\"}",
		W->resync ? "true" : "false");
	respond(200, json);
}

static void serve_sessions(const char *body)
{
	static char json[4096];
	int accepted = 0, duplicates = 0;
	size_t n = 0;

	n += (size_t)snprintf(json + n, sizeof(json) - n, "\"sessions\":[");

	for(const char *p = strstr(body, "{\"account\":"); p; p = strstr(p + 1, "{\"account\":"))
	{
		char title[16], started[24], ended[24], account[32];
		long seconds = json_number(p, "seconds");
		uint32_t total = 0;
		int duplicate = 0;

		json_text(p, "account", account, sizeof(account));
		json_text(p, "titleId", title, sizeof(title));
		json_text(p, "startedAt", started, sizeof(started));
		json_text(p, "endedAt", ended, sizeof(ended));

		for(uint32_t i = 0; i < W->taken_count; i++)
		{
			if(strcmp(W->taken[i].title, title) != 0) continue;
			if(strcmp(W->taken[i].started, started) == 0) duplicate = 1;
			total += W->taken[i].seconds;
		}

		if(duplicate) { duplicates++; note("DUPLICATE %s %ld", title, seconds); continue; }

		snprintf(W->taken[W->taken_count].title, sizeof(W->taken[0].title), "%s", title);
		snprintf(W->taken[W->taken_count].started, sizeof(W->taken[0].started), "%s", started);
		W->taken[W->taken_count++].seconds = (uint32_t)seconds;
		total += (uint32_t)seconds;

		note("SESSION %s %ld from %s to %s as=%s", title, seconds, started, ended, account);
		n += (size_t)snprintf(json + n, sizeof(json) - n,
			"%s{\"titleId\":\"%s\",\"startedAt\":\"%s\",\"endedAt\":\"%s\",\"seconds\":%ld,\"totalSeconds\":%u}",
			accepted ? "," : "", title, started, ended, seconds, total);
		accepted++;
	}

	if(W->cut_when_taken) { W->cut_when_taken = 0; note("POWER CUT"); _exit(0); }

	static char whole[4608];
	snprintf(whole, sizeof(whole), "{\"accepted\":%d,\"duplicates\":%d,\"rejected\":[],"
		"\"sessionsWatermark\":\"2026-01-01T00:00:00.000Z\",%s]}", accepted, duplicates, json);
	respond(200, whole);
}

static void serve_trophies(const char *body)
{
	char account[32], set[20], earned[24], json[96];
	int sent = 0, unseen = 0, skipped = 0, first = 1;

	json_text(body, "account", account, sizeof(account));
	json_text(body, "setId", set, sizeof(set));

	if(strcmp(set, W->refused) == 0)
	{
		note("REFUSED %s", set);
		respond(400, "{\"error\":\"Invalid trophies\"}");
		return;
	}

	for(uint32_t i = 0; i < W->seeded_count; i++) if(strcmp(W->seeded[i], account) == 0) first = 0;
	if(first) snprintf(W->seeded[W->seeded_count++], sizeof(W->seeded[0]), "%s", account);

	for(const char *p = strstr(body, "{\"id\":"); p; p = strstr(p + 1, "{\"id\":"))
	{
		uint32_t id = (uint32_t)atol(p + 6);
		int have = 0;

		for(uint32_t i = 0; i < W->known_count && !have; i++)
			have = W->known[i].id == id && strcmp(W->known[i].set, set) == 0 &&
			       strcmp(W->known[i].account, account) == 0;

		sent++;

		/* As the server does: a time more than an hour ahead of its own is not
		 * believed, and the trophy is passed over without a word. */
		json_text(p, "earnedAt", earned, sizeof(earned));
		if(iso_seconds(earned) > W->now + 3600) { skipped++; continue; }

		if(have) continue;

		snprintf(W->known[W->known_count].account, sizeof(W->known[0].account), "%s", account);
		snprintf(W->known[W->known_count].set, sizeof(W->known[0].set), "%s", set);
		W->known[W->known_count++].id = id;
		unseen++;
	}

	/* As the server does: its request to send everything ends with the first set it takes. */
	W->resync = 0;

	note("TROPHIES %s as=%s sent=%d new=%d skipped=%d at=%s", set, account, sent, unseen, skipped, where());
	snprintf(json, sizeof(json), "{\"new\":%d,\"known\":%d,\"firstSeed\":%s}", unseen, sent - skipped - unseen,
	         first ? "true" : "false");
	respond(200, json);
}

static char   request[16384];
static size_t request_len;

static void serve(void)
{
	request[request_len] = 0;

	const char *body = strstr(request, "\r\n\r\n");
	body = body ? body + 4 : "";

	if(W->server == SERVER_ROUTER)
	{
		note("ROUTER");
		reply_len = (size_t)snprintf(reply, sizeof(reply),
			"HTTP/1.1 200 OK\r\nDate: Thu, 01 Jan 2015 00:12:00 GMT\r\nContent-Type: text/html\r\n\r\n"
			"<html><title>No internet connection</title></html>");
		reply_at = 0;
	}
	else if(W->server == SERVER_GATEWAY)
	{
		note("GATEWAY 502");
		reply_len = (size_t)snprintf(reply, sizeof(reply),
			"HTTP/1.1 502 Bad Gateway\r\nDate: Thu, 01 Jan 2015 00:12:00 GMT\r\nContent-Type: text/html\r\n\r\n"
			"<html><title>Bad gateway</title></html>");
		reply_at = 0;
	}
	else if(W->server == SERVER_ERROR)
	{
		note("ERROR 500 %.*s", (int)strcspn(request, " \r") + (int)strcspn(request + strcspn(request, " \r") + 1, " \r") + 1, request);
		respond(500, "{\"error\":\"Internal error\"}");
	}
	else if(W->server == SERVER_UNLINKED && !strstr(request, "another-token"))
	{
		note("REFUSED %.*s", (int)strcspn(request + 5, " "), request + 5);
		respond(401, "{\"error\":\"Invalid or missing device token\"}");
	}
	else if(strncmp(request, "POST /ingest/v1/heartbeat ", 26) == 0) serve_heartbeat(body);
	else if(strncmp(request, "POST /ingest/v1/sessions ", 25) == 0) serve_sessions(body);
	else if(strncmp(request, "POST /ingest/v1/trophies ", 25) == 0) serve_trophies(body);
	else respond(404, "{\"error\":\"Not found\"}");
}

/* ---------- the network: one request, one response, then the socket closes ---------- */

static int sim_socket(int family, int type, int protocol)
{
	(void)family; (void)type; (void)protocol;
	request_len = reply_len = reply_at = 0;
	return 3;
}

/* Reaching the server takes time. */
static int sim_connect(int s, const struct sockaddr *address, socklen_t size)
{
	(void)s; (void)address; (void)size;
	busy();
	pass(W->slow ? (unsigned)W->slow : 1);
	if(W->server == SERVER_DOWN) { note("NO NETWORK"); return -1; }
	return 0;
}

static ssize_t sim_send(int s, const void *data, size_t size, int flags)
{
	(void)s; (void)flags;
	if(request_len + size >= sizeof(request)) { fprintf(stderr, "a request outgrew the simulator\n"); exit(2); }
	memcpy(request + request_len, data, size);
	request_len += size;
	return (ssize_t)size;
}

/* The response comes in pieces, as it does through a real network. */
static ssize_t sim_recv(int s, void *buf, size_t size, int flags)
{
	(void)s; (void)flags;
	if(!reply_len) serve();

	size_t n = reply_len - reply_at;
	if(n > 500) n = 500;
	if(n > size) n = size;

	memcpy(buf, reply + reply_at, n);
	reply_at += n;
	busy();
	return (ssize_t)n;
}

static int sim_setsockopt(int s, int level, int name, const void *value, socklen_t size)
{
	(void)s; (void)level; (void)name; (void)value; (void)size;
	return 0;
}

static int sim_socketclose(int s) { (void)s; return 0; }

static struct hostent *sim_gethostbyname(const char *name)
{
	static char address[4] = { 10, 0, 0, 1 };
	static char *list[2] = { address, NULL };
	static struct hostent host;

	(void)name;
	host.h_addrtype = AF_INET;
	host.h_length = 4;
	host.h_addr_list = list;
	return &host;
}

/* ---------- vsh: the running game, the profile, the notifications ---------- */

static int vsh_notify(int unused, const char *text)
{
	char line[300];
	size_t n = 0;

	(void)unused;
	for(; *text && n < sizeof(line) - 2; text++) line[n++] = *text == '\n' ? '|' : *text;
	line[n] = 0;
	note("TOAST %s", line);
	if(W->game_id[0] || W->loading) broken("SHOWN OVER A GAME", 7);
	return 0;
}

static int vsh_running_mode(void) { return W->game_id[0] || W->loading ? 1 : 0; }
static uint32_t vsh_game_process(void) { return W->process; }
static int vsh_view_find(const char *name) { (void)name; return !W->loading; }

static int32_t vsh_game_info(void *info)
{
	snprintf((char *)info + 0x04, 10, "%s", W->game_id);
	snprintf((char *)info + 0x14, 64, "%s", W->game_title);
	return 0;
}

static void *vsh_game_interface(int view, int number)
{
	static void *table[16];

	(void)view; (void)number;
	table[8] = (void *)vsh_game_info;
	return table;
}

static int32_t vsh_current_user(void) { return W->user; }

static void **vsh_users(void)
{
	static void *table[16];

	table[12] = (void *)vsh_current_user;
	return table;
}

static void *getNIDfunc(const char *module, uint32_t nid)
{
	if(strcmp(module, "vshtask") == 0 && nid == 0xA02D46E7) return (void *)vsh_notify;
	if(strcmp(module, "vshmain") == 0 && nid == 0xEB757101) return (void *)vsh_running_mode;
	if(strcmp(module, "vshmain") == 0 && nid == 0x0624D3AE) return W->no_process ? NULL : (void *)vsh_game_process;
	if(strcmp(module, "paf") == 0 && nid == 0xF21655F3) return (void *)vsh_view_find;
	if(strcmp(module, "paf") == 0 && nid == 0x23AFB290) return (void *)vsh_game_interface;
	if(strcmp(module, "xsetting") == 0 && nid == 0xCC56EB2D) return (void *)vsh_users;
	return NULL; /* the language and the console's name: the plugin goes on without */
}

/* ---------- the plugin itself ---------- */

#define socket        sim_socket
#define connect       sim_connect
#define send          sim_send
#define recv          sim_recv
#define setsockopt    sim_setsockopt
#define socketclose   sim_socketclose
#define gethostbyname sim_gethostbyname

#include "main.c"

#undef socket
#undef connect
#undef send
#undef recv
#undef setsockopt
#undef gethostbyname

/* ---------- a start of the console and what happens during it ---------- */

enum { GAME = 1, QUIT, EARN, OFF, UNLOAD, SERVER, RESYNC, CONFIG_EDIT, LOADING, CLOCK, DISK_FULL,
       MEMORY, THREADS, USER };

/* at: seconds since the console came on. */
typedef struct { int at; int what; const char *a; const char *b; int n; } event_t;

static const event_t *script;
static int script_len, script_at;
static int64_t boot_time;

static void put32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16); p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void put64(uint8_t *p, uint64_t v) { put32(p, (uint32_t)(v >> 32)); put32(p + 4, (uint32_t)v); }

#define SET_TROPHIES 30
#define SET_BLOCKS   (GOWITHME_TROP_HEADER_SIZE + GOWITHME_TROP_RECORD_SIZE)

/* The profile's TROPUSR.DAT of a set, made empty if it is not there. */
static file_t *trophy_file(int user, const char *set)
{
	char path[128];

	snprintf(path, sizeof(path), "/dev_hdd0/home/%08d/trophy/%s/TROPUSR.DAT", user, set);

	file_t *f = file_find(path);
	if(f) return f;

	f = file_make(path);
	f->size = SET_BLOCKS + SET_TROPHIES * GOWITHME_TROP_ENTRY_SIZE;
	memset(f->data, 0, f->size);

	put64(f->data, 0x818F54AD00010000ULL);
	put32(f->data + 8, 1);

	uint8_t *record = f->data + GOWITHME_TROP_HEADER_SIZE;
	put32(record, GOWITHME_TROP_TIME_BLOCK_ID);
	put32(record + 4, GOWITHME_TROP_ENTRY_PAYLOAD);
	put32(record + 12, SET_TROPHIES);
	put64(record + 16, SET_BLOCKS);

	for(uint32_t i = 0; i < SET_TROPHIES; i++)
	{
		uint8_t *e = f->data + SET_BLOCKS + i * GOWITHME_TROP_ENTRY_SIZE;
		put32(e, GOWITHME_TROP_TIME_BLOCK_ID);
		put32(e + 4, GOWITHME_TROP_ENTRY_PAYLOAD);
		put32(e + 8, i);
		put32(e + 16, i);
	}
	return f;
}

/* The system writes an earned trophy into the set's file: when is by the console's clock. */
static void earn_at(int user, const char *set, uint32_t id, int64_t when)
{
	file_t *f = trophy_file(user, set);
	uint8_t *e = f->data + SET_BLOCKS + id * GOWITHME_TROP_ENTRY_SIZE;

	put32(e + 20, 1);
	put32(e + 24, 0x2000);
	put64(e + 32, (uint64_t)(when + EPOCH_SEC) * 1000000ULL);
	f->mtime = when;
}

static void put_text(const char *path, const char *text)
{
	file_t *f = file_make(path);
	f->size = (uint32_t)strlen(text);
	memcpy(f->data, text, f->size);
	f->mtime = console_now();
}

enum { SAME_PROCESS = 1, WITH_PROCESS };

static uint32_t new_process(void) { return 0x1000000 + (++W->processes << 8); }

static void run_events(void)
{
	while(script_at < script_len && script[script_at].at <= W->now - boot_time)
	{
		const event_t *e = &script[script_at++];

		switch(e->what)
		{
		/* From the XMB, or in the middle of a game: its next part, a program of its
		 * own, which only the process tells from the first. vsh gives the process
		 * with the name or, with WITH_PROCESS, before it. With SAME_PROCESS nothing
		 * starts: what runs has no name for a while. */
		case LOADING:
			W->loading = 1;
			note("LOADING");
			if(e->n == SAME_PROCESS) break;
			if(!W->no_process || !W->started) W->started = W->now;
			W->process = e->n == WITH_PROCESS ? new_process() : 0;
			break;
		case GAME:
			if(!W->loading && strcmp(W->game_id, e->a) != 0) W->started = W->now;
			if(!W->process || (!W->loading && strcmp(W->game_id, e->a) != 0)) W->process = new_process();
			W->loading = 0;
			snprintf(W->game_id, sizeof(W->game_id), "%s", e->a);
			snprintf(W->game_title, sizeof(W->game_title), "%s", e->b);
			note("GAME %s", e->a);
			break;
		case QUIT:   W->game_id[0] = 0; W->loading = 0; W->process = 0; W->started = 0; note("QUIT"); break;
		case EARN:   earn_at(W->user, e->a, (uint32_t)e->n, console_now()); note("EARN %s %d", e->a, e->n); break;
		case OFF:    note("OFF"); _exit(0);
		case UNLOAD: note("UNLOAD"); gowithme_running = 0; break;
		case SERVER: W->server = e->n; break;
		case RESYNC: W->resync = 1; break;
		case CLOCK:  W->skew += e->n; note("CLOCK"); break;
		case DISK_FULL: W->disk_full = e->n; break;
		case MEMORY:  W->free_memory = (uint32_t)e->n; note("MEMORY"); break;
		case THREADS: W->no_threads = !e->n; break;
		case USER:    W->user = e->n; note("USER"); break;
		case CONFIG_EDIT: put_text("/dev_hdd0/plugins/gowithme.club.cfg", e->a); note("CONFIG"); break;
		}
	}

	if(W->now - boot_time > 24 * 3600) { note("NEVER ENDED"); _exit(4); }
}

static int failures;

/* The console comes on, the plugin loads, the script plays; it ends with the
 * console switched off, the plugin unloaded, or a power cut. */
static void boot_with(const event_t *events, int count)
{
	fflush(stdout);
	W->game_id[0] = 0;
	W->loading = 0;
	W->process = 0;
	W->started = 0;
	W->changes = 0;
	note("ON");

	pid_t child = fork();
	if(child == 0)
	{
		script = events;
		script_len = count;
		script_at = 0;
		boot_time = W->now;

		gowithme_running = 1;
		gowithme_thread(0);
		_exit(3);
	}

	int status = 0;
	waitpid(child, &status, 0);
	if(!WIFEXITED(status) || WEXITSTATUS(status) != 0)
	{
		printf("  FAIL the plugin did not survive the run (status %d)\n", status);
		failures++;
	}
}

#define boot(events) boot_with(events, (int)(sizeof(events) / sizeof(events[0])))

/* ---------- reading what happened ---------- */

/* The nth line with the text, n from 1; its time goes to *at. */
static const char *line(const char *text, int nth, int64_t *at)
{
	for(const char *p = W->log; p < W->log + W->log_len; p = strchr(p, '\n') + 1)
	{
		const char *end = strchr(p, '\n');
		const char *hit = strstr(p, text);

		if(!hit || hit > end || --nth) continue;
		if(at) *at = atoll(p);
		return strchr(p, ' ') + 1;
	}
	if(at) *at = -1;
	return NULL;
}

static int count(const char *text)
{
	int n = 0;
	while(line(text, n + 1, NULL)) n++;
	return n;
}

/* The lines with this text that say the console was there: "READ ... at=xmb". */
static int count_at(const char *text, const char *place)
{
	const char *l;
	int n = 0;

	for(int nth = 1; (l = line(text, nth, NULL)); nth++)
	{
		const char *at = strstr(l, " at="), *end = strchr(l, '\n');
		n += at && end && at < end && strncmp(at + 4, place, strlen(place)) == 0;
	}
	return n;
}

static int64_t when(const char *text, int nth)
{
	int64_t at;
	line(text, nth, &at);
	return at;
}

/* The number after a word of a line: "new=3" gives 3. */
static long number(const char *from, const char *word)
{
	const char *p = from ? strstr(from, word) : NULL;
	return p ? atol(p + strlen(word)) : -1;
}

static void check(const char *what, long got, long want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got %ld, expected %ld\n", what, got, want);
	failures++;
}

static void check_within(const char *what, long got, long from, long to)
{
	if(got >= from && got <= to) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got %ld, expected %ld to %ld\n", what, got, from, to);
	failures++;
}

/* The shortest time between two bursts of the plugin's work in a stretch: a
 * burst is seconds of disk or network use less than ten seconds apart. */
static long shortest_rest(int64_t from, int64_t to)
{
	long shortest = 1 << 30;
	int64_t burst = -1, last = -1;

	for(uint32_t i = 0; i < W->busy_count; i++)
	{
		int64_t at = W->busy[i];
		if(at < from || at > to) continue;

		if(last < 0 || at - last >= 10)
		{
			if(burst >= 0 && at - burst < shortest) shortest = (long)(at - burst);
			burst = at;
		}
		last = at;
	}
	return shortest;
}

/* How many seconds of a stretch the plugin used the disk or the network in. */
static int busy_seconds(int64_t from, int64_t to)
{
	int n = 0;
	for(uint32_t i = 0; i < W->busy_count; i++) n += W->busy[i] >= from && W->busy[i] <= to;
	return n;
}

/* How far the start the server has for a session, the nth line with the text, is
 * from the time of an event. A second more or less is the clocks' rounding. */
static long start_off_of(const char *text, int nth, int64_t started)
{
	const char *session = line(text, nth, NULL);
	const char *from = session ? strstr(session, "from ") : NULL;

	return from ? (long)(iso_seconds(from + 5) - started) : 1 << 30;
}

static long start_off(int nth, int64_t started) { return start_off_of("SESSION ", nth, started); }

/* The seconds of all the sessions of a game that the server has. */
static long played(const char *id)
{
	char text[32];
	const char *l;
	long sum = 0;

	snprintf(text, sizeof(text), "SESSION %s ", id);
	for(int nth = 1; (l = line(text, nth, NULL)); nth++) sum += number(l, text + 8);
	return sum;
}

/* The longest time without a heartbeat. */
static long longest_silence(void)
{
	long longest = 0;
	for(int nth = 2; when("HEARTBEAT ", nth) >= 0; nth++)
	{
		long gap = (long)(when("HEARTBEAT ", nth) - when("HEARTBEAT ", nth - 1));
		if(gap > longest) longest = gap;
	}
	return longest;
}

/* ---------- the consoles the stories start from ---------- */

#define CONFIG "/dev_hdd0/plugins/gowithme.club.cfg"

/* Whether vsh gives a program's process on the consoles made from here on. */
static int says_process = 1;

/* A console with the tracker just linked: a token, a profile, the line in autoexec.bat. */
static void new_console(void)
{
	memset(W, 0, sizeof(*W));
	W->no_process = !says_process;
	W->now = 1797000000; /* a day in December 2026 */
	W->now_us = 700000;
	W->skew_us = 600000;
	W->user = 1;
	W->free_memory = 1500;

	put_text(CONFIG, "token = simulated-token\r\n");
	put_text("/dev_hdd0/home/00000001/localusername", "skyrunner");
	put_text(GOWITHME_AUTOEXEC_FILE, GOWITHME_AUTOSTART_WAIT GOWITHME_LOAD_LINE "\r\n");
}

/* sets sets with five trophies each, earned long before the tracker came. */
static void history(int sets)
{
	char set[20];

	for(int s = 1; s <= sets; s++)
	{
		snprintf(set, sizeof(set), "NPWR%05d_00", s);
		for(uint32_t id = 0; id < 5; id++)
			earn_at(1, set, id, console_now() - 400 * 86400 + s * 3600 + id * 60);
	}
}

static void forget_the_log(void) { W->log_len = 0; W->busy_count = 0; }

/* SIM_LOG=1 prints what happened in every story, for reading a failure. */
static void story(const char *title)
{
	if(getenv("SIM_LOG") && W->log_len) fwrite(W->log, 1, W->log_len, stdout);
	printf("%s:\n", title);
}

/* The console's clock gains a second a night, and the next start falls on another
 * moment of one: the correction it learns is never quite the last one's. */
static void night_passes(void)
{
	W->now += 9 * 3600;
	W->now_us = (W->now_us + 370000) % 1000000;
	W->skew++;
}

/* A console that has had the tracker for a while: its sets have all gone. */
static void settled_console(int sets)
{
	const event_t idle[] = { { sets * 61 + 120, OFF, 0, 0, 0 } };

	new_console();
	history(sets);
	boot(idle);
	night_passes();
	forget_the_log();
}

/* ---------- the stories ---------- */

static void an_evening(void)
{
	story("an evening: play, earn a trophy, quit to the XMB");
	settled_console(3);

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 640, EARN, "NPWR00002_00", 0, 7 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2140, OFF, 0, 0, 0 },
	};
	boot(evening);

	const int64_t quit = on + 1840;
	const char *session = line("SESSION BLUS30001", 1, NULL);

	check("one session reaches the server", count("SESSION "), 1);
	check("and is not sent twice", count("DUPLICATE "), 0);
	check_within("it is half an hour long, as measured", number(session, "BLUS30001 "), 1740, 1860);

	check("the trophy set goes once", count("TROPHIES "), 1);
	check("it is the set of the trophy earned", count("TROPHIES NPWR00002_00"), 1);
	check("with one trophy new to the server", number(line("TROPHIES ", 1, NULL), "new="), 1);
	check_within("after the game was quit", when("TROPHIES ", 1) - quit, 0, 66);
	check("no trophy file is read while the game runs", count("at=BLUS30001"), 0);

	check("the session's notification shows once", count("TOAST Road Game"), 1);
	check_within("a little after the XMB is back", when("TOAST Road Game", 1) - quit, 11, 75);
	check("one notification for the trophy", count("TOAST New trophies: 1"), 1);
	check("and no other about trophies", count("TOAST New trophies"), 1);
	check_within("a cycle after the session's", when("TOAST New trophies", 1) - when("TOAST Road Game", 1), 40, 62);

	check_within("a heartbeat a minute, with the game in it", count("HEARTBEAT BLUS30001"), 28, 31);
	check_within("the plugin rests a minute between its cycles in a game", shortest_rest(on + 120, quit - 60), 60, 64);
	check_within("and on the XMB, from the start to the switch-off", shortest_rest(on, on + 2140), 60, 64);

	/* The same evening, with another game started while the notification waits
	 * for the XMB to be drawn. */
	const int cycle = (int)(when("SESSION ", 1) - on);

	settled_console(3);
	const event_t hurried[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, QUIT, 0, 0, 0 },
		{ cycle + 6, GAME, "BLES40002", "Sky Game", 0 },
		{ cycle + 600, OFF, 0, 0, 0 },
	};
	boot(hurried);

	check("a game started before the notification is due: the session still goes", count("SESSION BLUS30001"), 1);
	check("and its notification is not shown over that game, then or later", count("TOAST Road Game"), 0);
}

static void switched_off_from_the_game(void)
{
	story("the console is switched off from the game");
	settled_console(3);

	const event_t played[] = {
		{ 30, GAME, "BLUS30001", "Road Game", 0 },
		{ 630, EARN, "NPWR00003_00", 0, 9 },
		{ 1230, OFF, 0, 0, 0 },
	};
	boot(played);

	check("nothing of the session has gone yet", count("SESSION "), 0);
	check("nor of the trophy", count("TROPHIES "), 0);

	night_passes();
	const int64_t on = W->now;
	const event_t next_day[] = { { 300, OFF, 0, 0, 0 } };
	boot(next_day);

	check("the session reaches the server after the next start", count("SESSION BLUS30001"), 1);
	check("and is not sent twice", count("DUPLICATE "), 0);
	check_within("twenty minutes, to the last snapshot", number(line("SESSION ", 1, NULL), "BLUS30001 "), 1080, 1200);
	check("its notification shows", count("TOAST Road Game"), 1);
	check_within("after the one about the start", when("TOAST Road Game", 1) - when("TOAST gowithme.club started", 2), 10, 20);

	check("the trophy's set goes", count("TROPHIES NPWR00003_00"), 1);
	check("and nothing else is sent again", count("TROPHIES "), 1);
	check_within("in the first cycle", when("TROPHIES ", 1) - on, 10, 20);
	check("one notification for the trophy", count("TOAST New trophies: 1"), 1);
	check("and no other about trophies", count("TOAST New trophies"), 1);
}

static void a_newly_linked_console(void)
{
	story("a newly linked console with forty sets of history");
	new_console();
	history(40);

	const int64_t on = W->now;
	const event_t first_day[] = {
		{ 200, GAME, "BLUS30001", "Road Game", 0 },
		{ 500, EARN, "NPWR00035_00", 0, 20 },
		{ 800, QUIT, 0, 0, 0 },
		{ 1000, OFF, 0, 0, 0 },
	};
	boot(first_day);

	int64_t at;
	int before_the_game = 0;
	const char *after_quit = NULL;

	while((after_quit = line("TROPHIES ", before_the_game + 1, &at)) && at < on + 800) before_the_game++;

	check("three cycles before the game: six sets go in each", before_the_game, 18);
	check_within("the session's notification does not wait for the rest", when("TOAST Road Game", 1) - on - 800, 11, 75);
	check("the set with the new trophy goes first after the game",
	      after_quit && strncmp(after_quit, "TROPHIES NPWR00035_00", 21) == 0, 1);
	check("with its history: six trophies", number(after_quit, "sent="), 6);
	check("the notification counts the one earned, not the history", count("TOAST New trophies: 1"), 1);
	check("and there is no other about trophies", count("TOAST New trophies"), 1);

	night_passes();
	const event_t second_day[] = { { 500, OFF, 0, 0, 0 } };
	boot(second_day);

	check("every set has gone, each once", count("TROPHIES "), 40);
	check("the server has all of it", W->known_count, 40 * 5 + 1);
	check("the rest of the history brings no notification", count("TOAST New trophies"), 1);

	night_passes();
	forget_the_log();
	const event_t third_day[] = { { 300, OFF, 0, 0, 0 } };
	boot(third_day);

	check("a later start sends no set again", count("TROPHIES "), 0);
	check("and reads none", count("READ "), 0);
}

static void three_sets_in_one_game(void)
{
	story("trophies of three sets earned before the XMB is seen again");
	settled_console(4);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 300, EARN, "NPWR00002_00", 0, 7 },
		{ 400, EARN, "NPWR00002_00", 0, 8 },
		{ 500, EARN, "NPWR00004_00", 0, 7 },
		{ 600, EARN, "NPWR00001_00", 0, 7 },
		{ 900, QUIT, 0, 0, 0 },
		{ 1400, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("the three sets go", count("TROPHIES "), 3);
	check_within("the newest first, a cycle ahead", when("TROPHIES NPWR00004_00", 1) - when("TROPHIES NPWR00001_00", 1), 55, 65);
	check_within("the oldest last, right after the other", when("TROPHIES NPWR00002_00", 1) - when("TROPHIES NPWR00004_00", 1), 1, 5);
	check("one notification with the sum, when all of them have gone", count("TOAST New trophies: 4"), 1);
	check("and no other about trophies", count("TOAST New trophies"), 1);
}

static void a_game_started_as_the_console_comes_on(void)
{
	story("a newly linked console goes straight into a game and is switched off from it");
	new_console();
	history(6);

	const event_t straight_in[] = {
		{ 5, GAME, "BLUS30001", "Road Game", 0 },
		{ 600, EARN, "NPWR00005_00", 0, 9 },
		{ 1200, OFF, 0, 0, 0 },
	};
	boot(straight_in);
	check("the plugin never saw the XMB: no trophy set has gone", count("TROPHIES "), 0);
	check("nor was anything shown", count("TOAST "), 0);
	check("and the site knew of the game", count("HEARTBEAT BLUS30001") > 15, 1);

	night_passes();
	const event_t next_day[] = { { 300, OFF, 0, 0, 0 } };
	boot(next_day);

	check("at the next start the set of the trophy goes first, ahead of the history",
	      line("TROPHIES ", 1, NULL) && strncmp(line("TROPHIES ", 1, NULL), "TROPHIES NPWR00005_00", 21) == 0, 1);
	check("and the trophy is counted", count("TOAST New trophies: 1"), 1);
	check("alone", count("TOAST New trophies"), 1);
}

static void the_profile_is_renamed(void)
{
	story("the profile gets another name");
	settled_console(3);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 300, EARN, "NPWR00001_00", 0, 11 },
		{ 600, QUIT, 0, 0, 0 },
		{ 800, OFF, 0, 0, 0 },
	};
	boot(evening);
	check("a trophy is earned and counted under the old name", count("TOAST New trophies: 1"), 1);

	night_passes();
	forget_the_log();
	put_text("/dev_hdd0/home/00000001/localusername", "nightowl");
	const event_t renamed[] = { { 400, OFF, 0, 0, 0 } };
	boot(renamed);

	check("every set goes again, under the new name", count("as=nightowl"), 3);
	check("none under the old one", count("as=skyrunner"), 0);
	check("all of it is new to the server", count("new=0"), 0);
	check("and none of it is called new", count("TOAST New trophies"), 0);

	night_passes();
	forget_the_log();
	const event_t another[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 300, EARN, "NPWR00001_00", 0, 12 },
		{ 600, QUIT, 0, 0, 0 },
		{ 800, OFF, 0, 0, 0 },
	};
	boot(another);
	check("the next trophy earned is counted, alone", count("TOAST New trophies: 1"), 1);
	check("with no other count", count("TOAST New trophies"), 1);
}

static void an_update_from_a_build_without_marks(void)
{
	story("the first start of a build that keeps marks, on a console the server knows");
	settled_console(3);
	file_find("/dev_hdd0/tmp/gowithme.club/trophies.bin")->used = 0;

	const event_t run[] = {
		{ 300, GAME, "BLUS30001", "Road Game", 0 },
		{ 400, EARN, "NPWR00003_00", 0, 14 },
		{ 500, EARN, "NPWR00003_00", 0, 15 },
		{ 700, QUIT, 0, 0, 0 },
		{ 900, OFF, 0, 0, 0 },
	};
	boot(run);

	check("the sets go once more", count("TROPHIES "), 4);
	check("the two trophies earned are counted", count("TOAST New trophies: 2"), 1);
	check("and nothing else", count("TOAST New trophies"), 1);
}

static void the_token_arrives_later(void)
{
	story("the config gets its token while the plugin runs");
	new_console();
	history(2);
	put_text(CONFIG, "popups = true\r\n");

	const event_t run[] = {
		{ 200, CONFIG_EDIT, "token = simulated-token\r\n", 0, 0 },
		{ 600, OFF, 0, 0, 0 },
	};
	boot(run);

	check("nothing is sent without a token", when("HEARTBEAT ", 1) > when("CONFIG", 1), 1);
	check_within("the token is taken up within a cycle", when("HEARTBEAT ", 1) - when("CONFIG", 1), 0, 62);
	check("the trophy sets go", count("TROPHIES "), 2);

	night_passes();
	forget_the_log();
	const event_t relinked[] = {
		{ 100, CONFIG_EDIT, "token = another-token\r\n", 0, 0 },
		{ 500, OFF, 0, 0, 0 },
	};
	boot(relinked);

	check("with another token the sets go again", count("TROPHIES "), 2);
	check("and nothing is called new", count("TOAST New trophies"), 0);
}

static void the_console_is_unlinked(void)
{
	story("the console is unlinked on the site");
	settled_console(3);

	int64_t on = W->now;
	const event_t evening[] = {
		{ 200, SERVER, 0, 0, SERVER_UNLINKED },
		{ 400, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, EARN, "NPWR00001_00", 0, 11 },
		{ 1000, QUIT, 0, 0, 0 },
		{ 1300, GAME, "BLUS30002", "Second Game", 0 },
		{ 1700, QUIT, 0, 0, 0 },
		{ 11000, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("the player is told", count("TOAST Console unlinked"), 1);
	check_within("within two cycles", when("TOAST Console unlinked", 1) - on, 200, 330);
	check("and of nothing else after the start", count("TOAST "), 2);
	check("the key is asked about once an hour", count("REFUSED /ingest/v1/heartbeat"), 3);
	check("nothing else is asked", count("REFUSED "), 3);

	night_passes();
	forget_the_log();
	const event_t next[] = {
		{ 300, GAME, "BLUS30001", "Road Game", 0 },
		{ 900, OFF, 0, 0, 0 },
	};
	boot(next);
	check("the next start says nothing", count("TOAST "), 0);
	check("and asks once", count("REFUSED "), 1);

	night_passes();
	forget_the_log();
	const event_t offline[] = { { 0, SERVER, 0, 0, SERVER_DOWN }, { 300, OFF, 0, 0, 0 } };
	boot(offline);
	check("nor does one without a network", count("TOAST "), 0);

	night_passes();
	forget_the_log();
	const event_t relinked[] = {
		{ 0, SERVER, 0, 0, SERVER_UNLINKED },
		{ 200, CONFIG_EDIT, "token = another-token\r\n", 0, 0 },
		{ 800, OFF, 0, 0, 0 },
	};
	boot(relinked);
	check("linked again, every session goes", count("SESSION BLUS30001") * 10 + count("SESSION BLUS30002"), 21);
	check("and the trophy", count("TROPHIES NPWR00001_00") > 0, 1);
	check("and it is not called unlinked", count("TOAST Console unlinked"), 0);

	night_passes();
	forget_the_log();
	const event_t again[] = { { 300, OFF, 0, 0, 0 } };
	boot(again);
	check("the next start is as any other", count("TOAST gowithme.club started"), 1);

	story("the server refuses a key by mistake");
	settled_console(3);
	on = W->now;
	const event_t mistake[] = {
		{ 200, SERVER, 0, 0, SERVER_UNLINKED },
		{ 400, GAME, "BLUS30001", "Road Game", 0 },
		{ 900, QUIT, 0, 0, 0 },
		{ 1000, SERVER, 0, 0, SERVER_OK },
		{ 5000, GAME, "BLUS30002", "Second Game", 0 },
		{ 5400, QUIT, 0, 0, 0 },
		{ 5700, OFF, 0, 0, 0 },
	};
	boot(mistake);
	check("the session goes within the hour", count("SESSION BLUS30001"), 1);
	check_within("when the key is asked about", when("SESSION BLUS30001", 1) - on, 1000, 3960);
	check("the next one as always", count("TOAST Second Game"), 1);

	story("the console is unlinked while it is off, or with notifications off");
	settled_console(3);
	const event_t first[] = {
		{ 0, SERVER, 0, 0, SERVER_UNLINKED },
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 900, QUIT, 0, 0, 0 },
		{ 1200, OFF, 0, 0, 0 },
	};
	boot(first);
	check("told once the game is over", when("TOAST Console unlinked", 1) > when("QUIT", 1), 1);
	check("once", count("TOAST Console unlinked"), 1);

	settled_console(3);
	const event_t silent[] = {
		{ 0, SERVER, 0, 0, SERVER_UNLINKED },
		{ 0, CONFIG_EDIT, "token = simulated-token\r\npopups = false\r\n", 0, 0 },
		{ 400, CONFIG_EDIT, "token = simulated-token\r\npopups = true\r\n", 0, 0 },
		{ 700, OFF, 0, 0, 0 },
	};
	boot(silent);
	check("told when they are on again", count("TOAST Console unlinked"), 1);
	check("not before", when("TOAST Console unlinked", 1) > when("CONFIG", 2), 1);
}

static void more_sets_than_the_table_holds(void)
{
	story("a profile with more trophy sets than the marks table holds");
	new_console();
	history(GOWITHME_TROPHY_CACHE_MAX + 6);

	const event_t first[] = { { (GOWITHME_TROPHY_CACHE_MAX / 6 + 12) * 75, OFF, 0, 0, 0 } };
	boot(first);

	check("every set reaches the server", W->known_count, (GOWITHME_TROPHY_CACHE_MAX + 6) * 5);
	check("and nothing is called new", count("TOAST New trophies"), 0);

	char last[20], sent[40];
	snprintf(last, sizeof(last), "NPWR%05d_00", GOWITHME_TROPHY_CACHE_MAX + 5);
	snprintf(sent, sizeof(sent), "TROPHIES %s", last);

	night_passes();
	forget_the_log();
	const int64_t on = W->now;
	const event_t later[] = {
		{ 100, GAME, "BLUS30001", "Road Game", 0 },
		{ 300, EARN, last, 0, 9 },
		{ 600, QUIT, 0, 0, 0 },
		{ 1200, OFF, 0, 0, 0 },
	};
	boot(later);

	check("a trophy in a set without a mark is still sent", count(sent) > 0, 1);
	check("and counted once", count("TOAST New trophies: 1"), 1);
	check("with no other count", count("TOAST New trophies"), 1);
	check("sets without a mark go one in a cycle", count("TROPHIES ") <= count("HEARTBEAT xmb"), 1);
	check_within("still one cycle a minute", shortest_rest(on, on + 1200), 60, 64);
}

static void the_server_is_away(void)
{
	story("the server is away during the game and comes back");
	settled_console(3);

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 20, SERVER, 0, 0, SERVER_DOWN },
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 400, EARN, "NPWR00001_00", 0, 11 },
		{ 700, QUIT, 0, 0, 0 },
		{ 1000, SERVER, 0, 0, SERVER_OK },
		{ 1400, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("the session arrives once the server is back", count("SESSION BLUS30001"), 1);
	check_within("not before", when("SESSION ", 1) - on, 1000, 1070);
	check("the trophy arrives too", count("TROPHIES NPWR00001_00"), 1);
	check("and is counted once", count("TOAST New trophies: 1"), 1);
	check("with no other count", count("TOAST New trophies"), 1);

	story("the server answers with errors");
	settled_console(3);

	const event_t broken[] = {
		{ 5, SERVER, 0, 0, SERVER_ERROR },
		{ 30, EARN, "NPWR00001_00", 0, 11 },
		{ 630, SERVER, 0, 0, SERVER_OK },
		{ 900, OFF, 0, 0, 0 },
	};
	boot(broken);

	check_within("a set that fails is tried every other minute", count("ERROR 500 POST /ingest/v1/trophies"), 4, 6);
	check("and goes when the server recovers", count("TROPHIES NPWR00001_00"), 1);
	check("counted once", count("TOAST New trophies: 1"), 1);
}

static void the_server_asks_again(void)
{
	story("the server asks for every trophy set again");
	settled_console(10);

	static world_t before;
	memcpy(&before, W, sizeof(before));

	const event_t asked[] = { { 5, RESYNC, 0, 0, 0 }, { 60, OFF, 0, 0, 0 } };
	boot(asked);
	check("the sets start going again", count("TROPHIES "), 6);

	night_passes();
	const event_t rest[] = { { 500, OFF, 0, 0, 0 } };
	boot(rest);

	check("each set goes once more, and once only, across a restart", count("TROPHIES "), 10);
	check("nothing in them is new", count("new=0"), 10);
	check("so there is no notification", count("TOAST New trophies"), 0);

	/* It asks once: the first set it takes is its answer. */
	int whole = 0;
	for(int second = 11; second < 40; second++)
	{
		const event_t cut[] = { { 5, RESYNC, 0, 0, 0 }, { second, OFF, 0, 0, 0 } };

		memcpy(W, &before, sizeof(before));
		boot(cut);
		night_passes();
		boot(rest);

		int gone = 0;
		for(int s = 1; s <= 10; s++)
		{
			char sent[40];
			snprintf(sent, sizeof(sent), "TROPHIES NPWR%05d_00", s);
			gone += count(sent) > 0;
		}
		whole += gone == 10;
	}
	check("switched off at any second of it, the console still sends them all", whole, 29);
}

static void a_set_the_server_refuses(void)
{
	story("the server refuses one trophy set");
	new_console();
	history(3);
	snprintf(W->refused, sizeof(W->refused), "NPWR00002_00");

	const event_t run[] = { { 600, OFF, 0, 0, 0 } };
	boot(run);

	check("it is tried once in a run", count("REFUSED NPWR00002_00"), 1);
	check("the other sets go", count("TROPHIES "), 2);

	night_passes();
	boot(run);
	check("the next start tries it once more", count("REFUSED NPWR00002_00"), 2);

	W->refused[0] = 0;
	night_passes();
	boot(run);
	check("and it goes when the server takes it", count("TROPHIES NPWR00002_00"), 1);
	check("the others are not sent again", count("TROPHIES "), 3);
}

/* The plugin's minute can stand at any point when something happens on the
 * screen, so these stories are played once for every second of it. */
#define EVERY_MOMENT 64

static void a_game_started_at_any_moment(void)
{
	story("a game is started at every moment of the plugin's minute");

	static world_t before;
	int sent = 0, on_time = 0, whole = 0, seen = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const int64_t started = before.now + 200 + moment;
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 800 + moment, QUIT, 0, 0, 0 },
			{ 1000 + moment, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);

		const long length = number(line("SESSION ", 1, NULL), "BLUS30001 ");
		sent += count("SESSION ") == 1;
		on_time += start_off(1, started) >= 0 && start_off(1, started) <= 64;
		whole += length >= 600 - 64 && length <= 600 + 64;
		seen += when("HEARTBEAT BLUS30001", 1) - started <= 2 * 64;
	}
	check("the session goes every time", sent, EVERY_MOMENT);
	check("dated by the cycle that found the game, not by the one after it", on_time, EVERY_MOMENT);
	check("with its length", whole, EVERY_MOMENT);
	check("the site learns of the game within two cycles", seen, EVERY_MOMENT);

	story("and another right after it");
	int both = 0, apart = 0;

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const int64_t second = before.now + 805 + moment;
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 800 + moment, QUIT, 0, 0, 0 },
			{ 805 + moment, GAME, "BLES40002", "Sky Game", 0 },
			{ 1405 + moment, QUIT, 0, 0, 0 },
			{ 1600 + moment, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);

		const long one = number(line("SESSION BLUS30001", 1, NULL), "BLUS30001 ");
		const long two = number(line("SESSION BLES40002", 1, NULL), "BLES40002 ");
		both += count("SESSION ") == 2;
		apart += one >= 536 && one <= 669 && two >= 536 && two <= 664 &&
		         start_off(2, second) >= 0 && start_off(2, second) <= 64;
	}
	check("both sessions go every time", both, EVERY_MOMENT);
	check("each with its own time", apart, EVERY_MOMENT);
}

static void a_game_that_changes_its_part(void)
{
	story("a game leaves the screen nameless for a moment, loading its next part");

	static world_t before;
	int one = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));

	for(int how = 0; how <= WITH_PROCESS; how++)
		for(int moment = 0; moment < EVERY_MOMENT; moment++)
		{
			const event_t evening[] = {
				{ 40, GAME, "BLUS30001", "Road Game", 0 },
				{ 300 + moment, LOADING, 0, 0, how },
				{ 320 + moment, GAME, "BLUS30001", "Road Game", 0 },
				{ 640, QUIT, 0, 0, 0 },
				{ 800, OFF, 0, 0, 0 },
			};

			memcpy(W, &before, sizeof(before));
			boot(evening);
			one += count("SESSION ") == 1 && played("BLUS30001") >= 600 - 64;
		}
	check("it stays one session, whenever that happens", one, 3 * EVERY_MOMENT);

	story("and in its first two minutes, when the plugin has hardly seen it");
	int runs = 0;
	one = 0;
	for(int into = 20; into <= 110; into += 30)
		for(int moment = 0; moment < EVERY_MOMENT; moment++, runs++)
		{
			const int start = 200 + moment;
			const event_t evening[] = {
				{ start, GAME, "BLUS30001", "Road Game", 0 },
				{ start + into, LOADING, 0, 0, 0 },
				{ start + into + 15, GAME, "BLUS30001", "Road Game", 0 },
				{ start + 400, QUIT, 0, 0, 0 },
				{ start + 550, OFF, 0, 0, 0 },
			};

			memcpy(W, &before, sizeof(before));
			boot(evening);
			one += count("SESSION ") == 1 && played("BLUS30001") >= 400 - 2 * 64 && played("BLUS30001") <= 400 + 64;
		}
	check("one session, from the first look that finds its name", one, runs);
}

static void several_starts_in_a_row(void)
{
	story("a program is opened for less than a minute and a game started after it");

	static world_t before;
	int sent = 0, on_time = 0, runs = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));

	for(int stay = 20; stay <= 60; stay += 20)
		for(int moment = 0; moment < EVERY_MOMENT; moment++, runs++)
		{
			const int start = 200 + moment + stay + 8;
			const event_t evening[] = {
				{ 200 + moment, GAME, "BLES50003", "Some Program", 0 },
				{ 200 + moment + stay, QUIT, 0, 0, 0 },
				{ start, GAME, "BLUS30001", "Road Game", 0 },
				{ start + 300, QUIT, 0, 0, 0 },
				{ start + 450, OFF, 0, 0, 0 },
			};

			memcpy(W, &before, sizeof(before));
			boot(evening);

			const long off = start_off_of("SESSION BLUS30001", 1, before.now + start);
			sent += count("SESSION BLUS30001") == 1;
			on_time += off >= 0 && off <= 64;
		}
	check("the game's session goes every time", sent, runs);
	check("dated by the cycle that found the game", on_time, runs);

	story("two programs and a game, each found by a cycle of its own");
	int whole = 0, heard = 0;

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLES50003", "Some Program", 0 },
			{ 263 + moment, GAME, "BLES50004", "Other Program", 0 },
			{ 326 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 626 + moment, QUIT, 0, 0, 0 },
			{ 800 + moment, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);

		const long all = played("BLES50003") + played("BLES50004") + played("BLUS30001");
		whole += count("SESSION ") == 3 && all >= 426 - 64 && all <= 426 + 64;
		heard += longest_silence() < 300;
	}
	check("all three sessions go, and no minute between them is lost", whole, EVERY_MOMENT);
	check("the site does not take the console for switched off meanwhile", heard, EVERY_MOMENT);

	if(says_process)
	{
		story("two programs without a name, each found by a cycle of its own");
		int nothing = 0;

		for(int moment = 0; moment < EVERY_MOMENT; moment++)
		{
			const event_t evening[] = {
				{ 200 + moment, LOADING, 0, 0, WITH_PROCESS },
				{ 240 + moment, QUIT, 0, 0, 0 },
				{ 263 + moment, LOADING, 0, 0, WITH_PROCESS },
				{ 500 + moment, QUIT, 0, 0, 0 },
				{ 600 + moment, OFF, 0, 0, 0 },
			};

			memcpy(W, &before, sizeof(before));
			boot(evening);
			nothing += count("SESSION ") == 0;
		}
		check("each is left alone, and neither makes a session", nothing, EVERY_MOMENT);
	}

	story("one more of them, from the console's start");
	const event_t from_the_start[] = {
		{ 5, GAME, "BLES50003", "Some Program", 0 },
		{ 65, GAME, "BLES50004", "Other Program", 0 },
		{ 125, GAME, "BLES50005", "Third Program", 0 },
		{ 185, GAME, "BLUS30001", "Road Game", 0 },
		{ 600, QUIT, 0, 0, 0 },
		{ 800, OFF, 0, 0, 0 },
	};
	memcpy(W, &before, sizeof(before));
	W->crowded = 1;
	boot(from_the_start);
	check("all four sessions go", count("SESSION "), 4);
	check_within("the first is dated by the first look", start_off_of("SESSION BLES50003", 1, before.now + 5), 0, 10);
	check_within("the last by its own", start_off_of("SESSION BLUS30001", 1, before.now + 185), 0, 64);
	check("and nothing between them is lost",
	      played("BLES50003") + played("BLES50004") + played("BLES50005") + played("BLUS30001") >= 595 - 10, 1);
}

static void a_game_started_again(void)
{
	story("a game is quit and started again within the minute");

	static world_t before;
	int whole = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 500 + moment, QUIT, 0, 0, 0 },
			{ 525 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 825 + moment, QUIT, 0, 0, 0 },
			{ 1000 + moment, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);
		whole += count("SESSION ") <= 2 && played("BLUS30001") >= 625 - 2 * 64 && played("BLUS30001") <= 625 + 64;
	}
	check("both plays are recorded", whole, EVERY_MOMENT);
}

static void the_profile_is_switched(void)
{
	story("a game is quit and started again under another profile within the minute");

	static world_t before;
	int apart = 0;

	settled_console(3);
	put_text("/dev_hdd0/home/00000002/localusername", "nightowl");
	memcpy(&before, W, sizeof(before));

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 500 + moment, QUIT, 0, 0, 0 },
			{ 520 + moment, USER, 0, 0, 2 },
			{ 530 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 1130 + moment, QUIT, 0, 0, 0 },
			{ 1300 + moment, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);

		const char *first = line("SESSION ", 1, NULL), *second = line("SESSION ", 2, NULL);
		apart += count("SESSION ") == 2 && count("as=skyrunner") == 1 && count("as=nightowl") == 1 &&
		         number(first, "BLUS30001 ") <= 330 + 64 && number(second, "BLUS30001 ") >= 600 - 64;
	}
	check("each profile has its own session", apart, EVERY_MOMENT);
}

static void a_game_quit_at_once(void)
{
	story("a game is quit within its first minute and the profile is switched");

	static world_t before;
	int sent = 0, others = 0;

	settled_console(3);
	put_text("/dev_hdd0/home/00000002/localusername", "nightowl");
	memcpy(&before, W, sizeof(before));

	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t evening[] = {
			{ 200 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 230 + moment, QUIT, 0, 0, 0 },
			{ 240 + moment, USER, 0, 0, 2 },
			{ 500, OFF, 0, 0, 0 },
		};

		memcpy(W, &before, sizeof(before));
		boot(evening);
		sent += count("SESSION ");
		others += count("SESSION ") && !strstr(line("SESSION ", 1, NULL), "as=skyrunner");
	}
	check_within("it goes when a cycle has seen it", sent, 25, 40);
	check("under the profile that played it", others, 0);
}

static void a_screen_that_keeps_changing(void)
{
	story("something else is on the screen at every look");
	settled_console(3);
	W->crowded = 1;

	/* A minute and a few seconds is how far apart the looks are. */
	event_t events[21];
	for(int i = 0; i < 20; i++)
		events[i] = (event_t){ 100 + i * 63, i % 2 ? GAME : LOADING, "BLUS30001", "Road Game", 0 };
	events[20] = (event_t){ 100 + 20 * 63, OFF, 0, 0, 0 };

	const int64_t on = W->now;
	boot(events);
	check_within("the site does not take the console for switched off", longest_silence(), 120, 299);
	check_within("to the end", when("HEARTBEAT ", count("HEARTBEAT ")) - on, 100 + 16 * 63, 100 + 20 * 63);

	story("trophies wait to be told of, and something nameless comes and goes");
	settled_console(3);
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 640, EARN, "NPWR00002_00", 0, 7 },
		{ 1240, QUIT, 0, 0, 0 },
		{ 1600, OFF, 0, 0, 0 },
	};
	static world_t before;
	memcpy(&before, W, sizeof(before));
	boot(evening);
	const int toast = (int)(when("TOAST New trophies: 1", 1) - before.now);

	int late = 0;
	for(int ahead = 1; ahead < 50; ahead++)
	{
		const event_t visited[] = {
			evening[0], evening[1], evening[2],
			{ toast - ahead, LOADING, 0, 0, 0 },
			{ toast + 10, QUIT, 0, 0, 0 },
			{ toast + 400, OFF, 0, 0, 0 },
		};
		memcpy(W, &before, sizeof(before));
		boot(visited);
		late += count("TOAST New trophies: 1") == 1 && when("TOAST New trophies", 1) - before.now - toast - 10 >= 60;
	}
	check("the notification comes when the XMB has been there for a cycle again", late, 49);
}

static void a_slow_network(void)
{
	story("a request takes most of a minute, and a game is started meanwhile");

	static world_t before;
	int sent = 0, on_time = 0, quiet = 0;

	settled_console(3);
	W->slow = 40;
	memcpy(&before, W, sizeof(before));

	for(int moment = 5; moment < 5 + 2 * EVERY_MOMENT; moment++)
	{
		const event_t evening[] = {
			{ moment, GAME, "BLUS30001", "Road Game", 0 },
			{ moment + 900, QUIT, 0, 0, 0 },
			{ moment + 1300, OFF, 0, 0, 0 },
		};
		memcpy(W, &before, sizeof(before));
		boot(evening);

		sent += count("SESSION ") == 1;
		on_time += start_off(1, before.now + moment) >= 0 && start_off(1, before.now + moment) <= 64 + 40;
		quiet += count("at=BLUS30001") == 0;
	}
	check("the session goes every time", sent, 2 * EVERY_MOMENT);
	check("no more is lost of it than that request and a minute", on_time, 2 * EVERY_MOMENT);
	check("and no trophy file is read under the game", quiet, 2 * EVERY_MOMENT);

	/* At the console's start the first request goes before anything else. */
	memcpy(W, &before, sizeof(before));
	const event_t at_once[] = {
		{ 15, GAME, "BLUS30001", "Road Game", 0 },
		{ 915, QUIT, 0, 0, 0 },
		{ 1300, OFF, 0, 0, 0 },
	};
	boot(at_once);
	check_within("a game started during the first one is found right after it", start_off(1, before.now + 15), 30, 45);

	story("a slow network and a long history");
	new_console();
	history(40);
	W->slow = 9;
	const event_t first_minutes[] = { { 300, OFF, 0, 0, 0 } };
	boot(first_minutes);

	int64_t second = when("HEARTBEAT ", 2), at;
	int first_cycle = 0;
	while(line("TROPHIES ", first_cycle + 1, &at) && at < second) first_cycle++;
	check_within("fewer sets go in a cycle, so it stays short", first_cycle, 1, 3);
}

static void a_console_short_of_memory(void)
{
	story("vsh runs short of memory for five minutes of a game");
	settled_console(3);

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 600, MEMORY, 0, 0, 100 },
		{ 900, MEMORY, 0, 0, 1000 },
		{ 1240, QUIT, 0, 0, 0 },
		{ 1500, OFF, 0, 0, 0 },
	};
	boot(evening);
	check("the plugin takes nothing meanwhile", busy_seconds(on + 605, on + 899), 0);
	check("and does not try to", count("NO THREAD"), 0);
	check("the session goes, once", count("SESSION "), 1);
	check_within("whole", number(line("SESSION ", 1, NULL), "BLUS30001 "), 1136, 1264);
	check("with its notification", count("TOAST Road Game"), 1);

	story("a game is quit when there is no memory for a while");
	settled_console(3);

	const int64_t again = W->now;
	const event_t late[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 640, QUIT, 0, 0, 0 },
		{ 641, MEMORY, 0, 0, 20 },
		{ 760, MEMORY, 0, 0, 1500 },
		{ 1000, OFF, 0, 0, 0 },
	};
	boot(late);
	check("the session goes once there is", count("SESSION ") == 1 && when("SESSION ", 1) - again > 760, 1);

	story("there is little memory for as long as the game runs");
	static world_t before;
	int whole = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));
	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t starved[] = {
			{ 40, GAME, "BLUS30001", "Road Game", 0 },
			{ 110 + moment, MEMORY, 0, 0, 100 },
			{ 1240, QUIT, 0, 0, 0 },
			{ 1242, MEMORY, 0, 0, 1500 },
			{ 1500, OFF, 0, 0, 0 },
		};
		memcpy(W, &before, sizeof(before));
		boot(starved);
		whole += count("SESSION ") == 1 && played("BLUS30001") >= 1200 - 64 && played("BLUS30001") <= 1200 + 64;
	}
	check("the session goes whole when the game gives it back", whole, EVERY_MOMENT);

	story("the system gives no thread at the console's start");
	settled_console(3);

	const event_t none[] = {
		{ 1, THREADS, 0, 0, 0 },
		{ 100, THREADS, 0, 0, 1 },
		{ 300, EARN, "NPWR00001_00", 0, 11 },
		{ 600, OFF, 0, 0, 0 },
	};
	boot(none);
	check("the plugin tries once a minute", count("NO THREAD"), 2);
	check("and starts when it does", count("TOAST gowithme.club started") >= 1 && count("HEARTBEAT ") > 5, 1);
	check("with everything it does", count("TROPHIES NPWR00001_00"), 1);
}

static void two_games_in_a_row(void)
{
	story("a game is quit and another started within the minute");
	settled_console(3);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, QUIT, 0, 0, 0 },
		{ 720, GAME, "BLES40002", "Sky Game", 0 },
		{ 1400, QUIT, 0, 0, 0 },
		{ 1700, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("both sessions reach the server", count("SESSION "), 2);
	check("the first game's notification is not shown over the second", count("TOAST Road Game"), 0);
	check("the second game's shows on the XMB", count("TOAST Sky Game"), 1);
	check("no notification appears while a game runs",
	      when("TOAST Sky Game", 1) > when("QUIT", 2), 1);
}

static void a_clock_that_runs_behind(void)
{
	story("the console's clock is twenty years behind its trophies");
	new_console();
	history(3);
	W->skew = -20LL * 365 * 86400;

	const event_t run[] = {
		{ 300, GAME, "BLUS30001", "Road Game", 0 },
		{ 600, EARN, "NPWR00002_00", 0, 12 },
		{ 900, QUIT, 0, 0, 0 },
		{ 1300, OFF, 0, 0, 0 },
	};
	boot(run);

	check("the history goes", count("TROPHIES ") >= 3, 1);
	check("and is not called new", count("TOAST New trophies: 1"), count("TOAST New trophies"));
	check("the trophy earned now is counted", count("TOAST New trophies: 1"), 1);
	check("the session goes with the server's time, not the console's",
	      line("SESSION BLUS30001", 1, NULL) && strstr(line("SESSION BLUS30001", 1, NULL), "from 2026-") != NULL, 1);
}

static void a_config_cut_by_a_power_failure(void)
{
	story("the power failed while the installer was replacing the config");
	new_console();
	cellFsRename(CONFIG, CONFIG ".tmp");

	const event_t run[] = { { 100, OFF, 0, 0, 0 } };
	boot(run);
	check("a whole temporary file becomes the config", file_find(CONFIG) != NULL, 1);
	check("and the console is still linked", count("HEARTBEAT ") > 0, 1);

	new_console();
	file_find(CONFIG)->used = 0;
	put_text(CONFIG ".tmp", "token = simulated-tok");
	boot(run);
	check("a cut one is left alone", file_find(CONFIG) == NULL, 1);
	check("and nothing is sent with half a token", count("HEARTBEAT "), 0);
}

/* The first line with the text that is not earlier than from; its time, or -1. */
static int64_t first_after(const char *text, int64_t from)
{
	int64_t at;

	for(int n = 1; line(text, n, &at); n++) if(at >= from) return at;
	return -1;
}

static void a_game_that_loads(void)
{
	story("a game loads for minutes on a console with history still to send");
	new_console();
	history(20);

	const int64_t on = W->now;
	const event_t run[] = {
		{ 200, LOADING, 0, 0, 0 },
		{ 400, GAME, "BLUS30001", "Road Game", 0 },
		{ 900, QUIT, 0, 0, 0 },
		{ 1300, OFF, 0, 0, 0 },
	};
	boot(run);

	check("history goes before it", count("TROPHIES ") > 0 && when("TROPHIES ", 1) < on + 200, 1);
	check("no trophy file is read while it loads", count("at=loading"), 0);
	check("nor while it runs", count("at=BLUS30001"), 0);
	check("history goes on after it", first_after("TROPHIES ", on + 900) > 0, 1);
	check("the session is measured from the game's own start", number(line("SESSION ", 1, NULL), "BLUS30001 ") <= 560, 1);
}

static void a_game_started_during_a_cycle(void)
{
	story("a game is started while the plugin talks to the server");

	/* First without it, to learn when the cycles come. */
	const event_t quiet[] = { { 600, OFF, 0, 0, 0 } };
	new_console();
	history(20);
	const int64_t on = W->now;
	boot(quiet);
	const int during = (int)(when("HEARTBEAT xmb", 4) - on);

	new_console();
	history(20);
	const event_t started[] = {
		{ during, GAME, "BLUS30001", "Road Game", 0 },
		{ during + 300, OFF, 0, 0, 0 },
	};
	boot(started);
	check("that cycle finds the XMB and then the game", when("GAME ", 1) == when("HEARTBEAT ", 4), 1);
	check("and no longer reads a trophy file", count("at=BLUS30001"), 0);

	static world_t linked;
	int reads = 0, sets = 0;

	new_console();
	history(40);
	memcpy(&linked, W, sizeof(linked));
	for(int moment = 10; moment < 10 + 2 * EVERY_MOMENT; moment++)
	{
		const event_t amid_history[] = {
			{ moment, GAME, "BLUS30001", "Road Game", 0 },
			{ moment + 200, OFF, 0, 0, 0 },
		};
		memcpy(W, &linked, sizeof(linked));
		boot(amid_history);

		const int read = count_at("READ ", "BLUS30001"), sent = count_at("TROPHIES ", "BLUS30001");
		if(read > reads) reads = read;
		if(sent > sets) sets = sent;
	}
	check("a game started while the history goes: at most the set in hand is read under it", reads, 1);
	check("and sent", sets, 1);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 640, EARN, "NPWR00002_00", 0, 7 },
		{ 1240, QUIT, 0, 0, 0 },
		{ 1600, OFF, 0, 0, 0 },
	};
	settled_console(3);
	const int64_t evening_on = W->now;
	boot(evening);
	const int toast = (int)(when("TOAST New trophies: 1", 1) - evening_on);

	settled_console(3);
	const event_t hurried[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 640, EARN, "NPWR00002_00", 0, 7 },
		{ 1240, QUIT, 0, 0, 0 },
		{ toast, GAME, "BLES40002", "Sky Game", 0 },
		{ toast + 600, QUIT, 0, 0, 0 },
		{ toast + 1000, OFF, 0, 0, 0 },
	};
	boot(hurried);
	check("the count of new trophies is not shown over the game", first_after("TOAST New trophies", 0) > when("QUIT", 2), 1);
	check("but after it, once", count("TOAST New trophies: 1"), 1);

	/* And the other way round: the game is quit while its own heartbeat goes. */
	settled_console(3);
	const int64_t played_on = W->now;
	boot(evening);
	const int asked = (int)(when("HEARTBEAT BLUS30001", 5) - played_on);

	settled_console(3);
	const event_t quit_then[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ asked - 100, EARN, "NPWR00002_00", 0, 7 },
		{ asked, QUIT, 0, 0, 0 },
		{ asked + 400, OFF, 0, 0, 0 },
	};
	boot(quit_then);
	check("a game quit during a cycle: that cycle finds the game and then the XMB", when("QUIT", 1) == when("HEARTBEAT BLUS30001", 5), 1);
	check("its session goes before its trophies", when("SESSION BLUS30001", 1) < when("TROPHIES NPWR00002_00", 1), 1);
	check("and both go once", count("SESSION BLUS30001") + count("TROPHIES NPWR00002_00"), 2);
}

static void a_disk_that_does_not_read(void)
{
	story("a trophy file cannot be read to the end");
	new_console();
	history(3);
	snprintf(W->bad_set, sizeof(W->bad_set), "NPWR00002_00");
	W->bad_from = SET_BLOCKS + 2 * GOWITHME_TROP_ENTRY_SIZE;

	const event_t run[] = { { 600, OFF, 0, 0, 0 } };
	boot(run);
	check("a part of the set does not go for the whole", count("TROPHIES NPWR00002_00"), 0);
	check("the bad place is read once in a run", count("READ NPWR00002_00"), 1);
	check("the other sets go", count("TROPHIES "), 2);

	W->bad_set[0] = 0;
	night_passes();
	boot(run);
	check("the next start sends it whole", number(line("TROPHIES NPWR00002_00", 1, NULL), "sent="), 5);
	check("and nothing else again", count("TROPHIES "), 3);
}

static void a_file_the_plugin_does_not_know(void)
{
	story("a trophy file of a form the plugin does not know");
	new_console();
	history(3);
	put32(trophy_file(1, "NPWR00002_00")->data + 8, 0);

	const event_t run[] = { { 600, OFF, 0, 0, 0 } };
	boot(run);
	check("it is opened once in a run", count("READ NPWR00002_00"), 1);
	check("the other sets go", count("TROPHIES "), 2);

	/* What a later version would do with it: the file is the same, and it parses. */
	put32(trophy_file(1, "NPWR00002_00")->data + 8, 1);
	night_passes();
	boot(run);
	check("a later start tries it again", count("TROPHIES NPWR00002_00"), 1);
	check("and only it", count("TROPHIES "), 3);
}

static void a_clock_reset_after_its_trophies(void)
{
	story("the clock was reset by a dead battery after the trophies were earned");
	new_console();
	history(3);
	W->skew = -20LL * 365 * 86400;

	const event_t run[] = { { 400, OFF, 0, 0, 0 } };
	boot(run);
	check("the server passes them over: by the correction they are in the future", W->known_count, 0);
	check("each set goes once in a run", count("TROPHIES "), 3);

	W->skew = 0;
	night_passes();
	boot(run);
	check("with the clock set right the next start brings them all", W->known_count, 15);

	night_passes();
	forget_the_log();
	boot(run);
	check("and then they are done", count("TROPHIES "), 0);
}

static void a_config_that_comes_back(void)
{
	story("the config is missing at the start and comes back with the same token");
	settled_console(3);
	file_find(CONFIG)->used = 0;

	const event_t run[] = {
		{ 100, CONFIG_EDIT, "token = simulated-token\r\n", 0, 0 },
		{ 130, EARN, "NPWR00002_00", 0, 9 },
		{ 600, OFF, 0, 0, 0 },
	};
	boot(run);
	check("the console is linked again", count("HEARTBEAT ") > 0, 1);
	check("only the set with the new trophy goes", count("TROPHIES "), 1);
	check("and it is the right one", count("TROPHIES NPWR00002_00"), 1);
}

static int file_is(const char *path, const char *text)
{
	const file_t *f = file_find(path);
	return f && f->size == strlen(text) && memcmp(f->data, text, f->size) == 0;
}

static void the_line_in_the_autostart(void)
{
	const event_t run[] = { { 300, OFF, 0, 0, 0 } };
	int64_t written;

	story("autoexec.bat has the wait of an earlier version");
	new_console();
	put_text(GOWITHME_AUTOEXEC_FILE, "wait xmb\r\nwait 5\r\n" GOWITHME_LOAD_LINE "\r\n");
	boot(run);
	check("the line gets the present one", file_is(GOWITHME_AUTOEXEC_FILE, GOWITHME_AUTOSTART_WAIT GOWITHME_LOAD_LINE "\r\n"), 1);
	check("without a word about it", count("TOAST gowithme.club|Starts"), 0);

	written = file_find(GOWITHME_AUTOEXEC_FILE)->mtime;
	night_passes();
	boot(run);
	check("the next start leaves the file alone", file_find(GOWITHME_AUTOEXEC_FILE)->mtime == written, 1);

	story("autoexec.bat has no line of ours");
	file_find(GOWITHME_AUTOEXEC_FILE)->used = 0;
	forget_the_log();
	boot(run);
	check("it is put in", file_is(GOWITHME_AUTOEXEC_FILE, GOWITHME_AUTOSTART_WAIT GOWITHME_LOAD_LINE "\r\n"), 1);
	check("and the player hears of it once", count("TOAST gowithme.club|Starts"), 1);

	#define ANOTHER_PLUGIN "/loadprx.ps3?prx=/dev_hdd0/plugins/another.sprx\r\n"
	#define WITH_ANOTHER   ANOTHER_PLUGIN "wait xmb\r\nwait 5\r\n" GOWITHME_LOAD_LINE "\r\n"
	story("autoexec.bat is there and does not open, or does not read");
	put_text(GOWITHME_AUTOEXEC_FILE, WITH_ANOTHER);
	snprintf(W->shut, sizeof(W->shut), "%s", GOWITHME_AUTOEXEC_FILE);
	boot(run);
	check("one that does not open is left as it is", file_is(GOWITHME_AUTOEXEC_FILE, WITH_ANOTHER), 1);

	W->shut[0] = 0;
	W->bad_from = 0;
	snprintf(W->bad_set, sizeof(W->bad_set), "autoexec.bat");
	night_passes();
	boot(run);
	check("one that does not read, too", file_is(GOWITHME_AUTOEXEC_FILE, WITH_ANOTHER), 1);

	W->bad_set[0] = 0;
	night_passes();
	boot(run);
	check("when it reads, only our wait changes",
	      file_is(GOWITHME_AUTOEXEC_FILE, ANOTHER_PLUGIN GOWITHME_AUTOSTART_WAIT GOWITHME_LOAD_LINE "\r\n"), 1);
}

static void notifications_off(void)
{
	story("notifications are switched off in Settings");
	settled_console(3);
	put_text(CONFIG, "token = simulated-token\r\npopups = false\r\n");

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 400, EARN, "NPWR00001_00", 0, 11 },
		{ 700, QUIT, 0, 0, 0 },
		{ 1000, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("nothing is shown", count("TOAST "), 0);
	check("the session still goes", count("SESSION "), 1);
	check("and the trophy", count("TROPHIES NPWR00001_00"), 1);
}

static void the_plugin_is_unloaded(void)
{
	story("the plugin is unloaded during a game");
	settled_console(3);

	const event_t run[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 500, UNLOAD, 0, 0, 0 },
		{ 600, OFF, 0, 0, 0 },
	};
	boot(run);

	check("it leaves by itself", count("LEFT"), 1);
	check_within("within the five seconds the unload waits", when("LEFT", 1) - when("UNLOAD", 1), 0, 5);

	night_passes();
	const event_t next[] = { { 200, OFF, 0, 0, 0 } };
	boot(next);
	check("what was played reaches the server after the next start", count("SESSION BLUS30001"), 1);
}

/* Whether every heartbeat of the game and its session name the same start. */
static int one_start(const char *game)
{
	char find[32], since[24], from[24];
	const char *session, *beat;

	snprintf(find, sizeof(find), "SESSION %s", game);
	session = line(find, 1, NULL);
	if(!session || sscanf(strstr(session, "from "), "from %23s", from) != 1) return 0;

	snprintf(find, sizeof(find), "HEARTBEAT %s", game);
	for(int n = 1; (beat = line(find, n, NULL)) != NULL; n++)
		if(sscanf(strstr(beat, "since="), "since=%23s", since) != 1 || strcmp(since, from) != 0) return 0;

	return 1;
}

/* The nth session's end minus its start, less the length it claims. */
static long span_off(int nth)
{
	const char *session = line("SESSION ", nth, NULL);
	const char *from = session ? strstr(session, "from ") : NULL;
	const char *to = session ? strstr(session, " to ") : NULL;

	if(!from || !to) return 1 << 30;
	return (long)(iso_seconds(to + 4) - iso_seconds(from + 5)) - atol(session + strlen("SESSION BLUS30001 "));
}

static void an_answer_that_is_lost(void)
{
	story("the power goes after the server took the session, before its answer came");
	settled_console(3);
	W->cut_when_taken = 1;

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2400, OFF, 0, 0, 0 },
	};
	const event_t quiet[] = { { 300, OFF, 0, 0, 0 } };
	boot(evening);
	check("the server has it, the console does not know", count("SESSION ") == 1 && count("POWER CUT") == 1, 1);

	/* The console's clock gains four seconds by the next evening. */
	night_passes();
	W->skew += 4;
	boot(quiet);
	check("it goes again and the server knows it", count("DUPLICATE BLUS30001"), 1);
	check("so it is there once", count("SESSION "), 1);
	check_within("with the time it was played", start_off(1, on + 40), 0, 62);

	story("the same after an evening offline");
	settled_console(3);
	const int64_t offline_on = W->now;
	W->server = SERVER_DOWN;
	boot(evening);
	check("nothing goes", count("SESSION "), 0);

	night_passes();
	W->server = SERVER_OK;
	W->cut_when_taken = 1;
	boot(quiet);
	check("the next evening it goes, and the answer is lost", count("SESSION ") == 1 && count("POWER CUT") == 1, 1);

	night_passes();
	W->skew += 4;
	boot(quiet);
	check("it goes again and the server knows it", count("DUPLICATE BLUS30001"), 1);
	check("so it is there once", count("SESSION "), 1);
	check_within("with the time it was played", start_off(1, offline_on + 40), 0, 62);

	night_passes();
	forget_the_log();
	boot(quiet);
	check("and then it is done", count("SESSION ") + count("DUPLICATE "), 0);
}

static void sessions_an_earlier_version_left(void)
{
	story("an update finds sessions of the earlier version still waiting");
	settled_console(3);

	/* The console's clock is an hour fast, and the old lines have no marks. */
	W->skew = 3600;
	const int64_t left = W->now - 86400;
	char queue[512], started[24], ended[24];
	time_t from = (time_t)(left + W->skew), to = from + 1800;

	strftime(started, sizeof(started), "%Y-%m-%dT%H:%M:%SZ", gmtime(&from));
	strftime(ended, sizeof(ended), "%Y-%m-%dT%H:%M:%SZ", gmtime(&to));
	snprintf(queue, sizeof(queue), "{\"account\":\"skyrunner\",\"titleId\":\"BLES40002\",\"title\":\"Sky Game\","
	         "\"platform\":\"ps3\",\"startedAt\":\"%s\",\"endedAt\":\"%s\",\"seconds\":1800}\n", started, ended);
	put_text("/dev_hdd0/tmp/gowithme.club/queue.jsonl", queue);

	const event_t offline[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, QUIT, 0, 0, 0 },
		{ 900, OFF, 0, 0, 0 },
	};
	W->server = SERVER_DOWN;
	const int64_t on = W->now;
	boot(offline);

	/* The server answers with errors for a while, then takes them. */
	night_passes();
	const event_t next_day[] = {
		{ 400, SERVER, 0, 0, SERVER_OK },
		{ 700, OFF, 0, 0, 0 },
	};
	W->server = SERVER_ERROR;
	boot(next_day);

	check("they are offered several times", count("ERROR 500 POST /ingest/v1/sessions") > 3, 1);
	check("both go", count("SESSION "), 2);
	check_within("the old one with the time it was played", start_off(1, left), -5, 5);
	check_within("and the new one", start_off(2, on + 40), 0, 62);
}

static void the_network_comes_between_two_requests(void)
{
	story("the network comes up after the first heartbeat failed, on a console with a dead clock");

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, OFF, 0, 0, 0 },
	};
	const event_t quiet[] = { { 300, OFF, 0, 0, 0 } };

	/* First with the network away for good, to learn when the queue is offered. */
	settled_console(3);
	W->server = SERVER_DOWN;
	W->skew = -20LL * 365 * 86400;
	const int64_t played_on = W->now;
	boot(evening);
	night_passes();

	static world_t before;
	memcpy(&before, W, sizeof(before));
	forget_the_log();
	const int64_t on = W->now;
	boot(quiet);
	const int offered = (int)(when("NO NETWORK", 1) - on) + 1;

	memcpy(W, &before, sizeof(before));
	forget_the_log();
	const event_t up[] = { { offered, SERVER, 0, 0, SERVER_OK }, { 300, OFF, 0, 0, 0 } };
	boot(up);

	check("one session goes", count("SESSION "), 1);
	check("only after an answer has set the clock right", when("HEARTBEAT ", 1) >= 0 && when("HEARTBEAT ", 1) < when("SESSION ", 1), 1);
	check_within("so with the time it was played", start_off(1, played_on + 40), 0, 62);
}

static void a_snapshot_that_comes_back(void)
{
	story("the disk forgets that a closed session's snapshot was deleted");

	static world_t before;
	static file_t snapshot;
	const event_t in_the_game[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, OFF, 0, 0, 0 },
	};
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2400, OFF, 0, 0, 0 },
	};
	const event_t quiet[] = { { 300, OFF, 0, 0, 0 } };
	const char *path = "/dev_hdd0/tmp/gowithme.club/open.jsonl";

	settled_console(3);
	memcpy(&before, W, sizeof(before));
	boot(in_the_game);
	memcpy(&snapshot, file_find(path), sizeof(snapshot));

	memcpy(W, &before, sizeof(before));
	boot(evening);
	check("the session has gone", count("SESSION "), 1);
	check("with its notification", count("TOAST Road Game"), 1);

	memcpy(file_make(path), &snapshot, sizeof(snapshot));
	night_passes();
	boot(quiet);
	check("the server knows the snapshot for the same session", count("DUPLICATE BLUS30001"), 1);
	check("and does not take it for another", count("SESSION "), 1);
	check("the notification is not shown again", count("TOAST Road Game"), 1);
}

static void a_clock_that_moves(void)
{
	story("the console's clock jumps ahead by three seconds during the game");
	settled_console(3);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 900, CLOCK, 0, 0, 3 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2000, OFF, 0, 0, 0 },
	};
	boot(evening);
	check("the start stays what it was, in every heartbeat and in the session", one_start("BLUS30001"), 1);
	check("and the end is as far from it as the session is long", span_off(1), 0);
	check("the session goes once", count("SESSION ") == 1 && count("DUPLICATE ") == 0, 1);

	story("the player sets the console's clock two years ahead and starts a game");
	settled_console(3);

	const int64_t on = W->now;
	const event_t cheating[] = {
		{ 130, CLOCK, 0, 0, 2 * 365 * 86400 },
		{ 131, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2000, OFF, 0, 0, 0 },
	};
	boot(cheating);
	check("the session goes", count("SESSION "), 1);
	check_within("with the time it was played", start_off(1, on + 131), 0, 62);

	story("the same while something in front of the server answers that it is away");
	settled_console(3);

	const int64_t again = W->now;
	const event_t behind[] = {
		{ 130, CLOCK, 0, 0, 2 * 365 * 86400 },
		{ 131, SERVER, 0, 0, SERVER_GATEWAY },
		{ 132, GAME, "BLUS30001", "Road Game", 0 },
		{ 600, SERVER, 0, 0, SERVER_OK },
		{ 1840, QUIT, 0, 0, 0 },
		{ 2000, OFF, 0, 0, 0 },
	};
	boot(behind);
	check("its page was seen during the game", count("GATEWAY") > 3, 1);
	check("the session goes", count("SESSION "), 1);
	check_within("with the time it was played", start_off(1, again + 132), 0, 62);

	story("the same without a network until the game is over");
	settled_console(3);

	const int64_t alone = W->now;
	const event_t unplugged[] = {
		{ 130, CLOCK, 0, 0, 2 * 365 * 86400 },
		{ 131, SERVER, 0, 0, SERVER_DOWN },
		{ 132, GAME, "BLUS30001", "Road Game", 0 },
		{ 1840, QUIT, 0, 0, 0 },
		{ 1960, SERVER, 0, 0, SERVER_OK },
		{ 2400, OFF, 0, 0, 0 },
	};
	boot(unplugged);
	check("the session goes", count("SESSION "), 1);
	check_within("with the time it was played", start_off(1, alone + 132), -1, 62);

	story("the same with a game the plugin sees only once");

	static world_t before;
	int sent = 0, right = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));
	for(int moment = 0; moment < EVERY_MOMENT; moment++)
	{
		const event_t tried[] = {
			{ 130 + moment, CLOCK, 0, 0, 2 * 365 * 86400 },
			{ 135 + moment, GAME, "BLUS30001", "Road Game", 0 },
			{ 185 + moment, QUIT, 0, 0, 0 },
			{ 600, OFF, 0, 0, 0 },
		};
		memcpy(W, &before, sizeof(before));
		boot(tried);
		sent += count("SESSION ");
		right += count("SESSION ") && start_off(1, before.now + 135 + moment) >= -1 && start_off(1, before.now + 135 + moment) <= 62;
	}
	check_within("it goes when a cycle has seen it", sent, 40, 60);
	check("with the time it was played", right, sent);
}

static void no_network_all_evening(void)
{
	story("there is no network from the console's start");
	settled_console(3);

	static world_t before;
	memcpy(&before, W, sizeof(before));

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, QUIT, 0, 0, 0 },
		{ 1000, OFF, 0, 0, 0 },
	};
	W->server = SERVER_DOWN;
	boot(evening);

	const char *toast = line("TOAST Road Game", 1, NULL);
	check("the session's notification says why it has not gone", toast && strstr(toast, "(-3)") != NULL, 1);

	/* The last failed request of the game, and the network right behind it. */
	int nth = 1;
	while(when("NO NETWORK", nth + 1) >= 0 && when("NO NETWORK", nth + 1) - on < 700) nth++;
	const int up = (int)(when("NO NETWORK", nth) - on) + 1;

	story("the network comes up in the last minute of the game");
	memcpy(W, &before, sizeof(before));
	const event_t lucky[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ up, SERVER, 0, 0, SERVER_OK },
		{ up + 10, QUIT, 0, 0, 0 },
		{ 1000, OFF, 0, 0, 0 },
	};
	W->server = SERVER_DOWN;
	boot(lucky);

	check("the session goes at once", count("SESSION BLUS30001"), 1);
	check_within("in the first minute on the XMB", when("SESSION ", 1) - on - up - 10, 0, 62);
	check_within("with the time it was played", start_off(1, on + 40), 0, 62);
	toast = line("TOAST Road Game", 1, NULL);
	check("and its notification says so", toast && strstr(toast, "recorded") != NULL, 1);
}

static void the_router_answers(void)
{
	story("the internet is down and the router answers with a page of its own");
	settled_console(3);

	const int64_t on = W->now;
	const event_t evening[] = {
		{ 20, SERVER, 0, 0, SERVER_ROUTER },
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 400, EARN, "NPWR00001_00", 0, 11 },
		{ 700, QUIT, 0, 0, 0 },
		{ 1000, SERVER, 0, 0, SERVER_OK },
		{ 1400, OFF, 0, 0, 0 },
	};
	boot(evening);

	check("its 200 is not taken for the server's", count("ROUTER") > 10, 1);
	check("the session arrives once the internet is back", count("SESSION BLUS30001"), 1);
	check_within("with the time it was played, not the router's", start_off(1, on + 40), 0, 62);
	check("the trophy arrives too", count("TROPHIES NPWR00001_00"), 1);

	story("the router answers from the console's start to its switch-off");
	settled_console(3);

	const int64_t off_line = W->now;
	const event_t alone[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, OFF, 0, 0, 0 },
	};
	W->server = SERVER_ROUTER;
	boot(alone);

	night_passes();
	W->server = SERVER_OK;
	const event_t next_day[] = { { 300, OFF, 0, 0, 0 } };
	boot(next_day);
	check("the session arrives the next day", count("SESSION BLUS30001"), 1);
	check_within("with the time it was played", start_off(1, off_line + 40), 0, 62);
}

static void a_full_disk(void)
{
	story("the disk is full when the game is quit");
	settled_console(3);

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1200, DISK_FULL, 0, 0, 1 },
		{ 1210, QUIT, 0, 0, 0 },
		{ 1500, OFF, 0, 0, 0 },
	};
	boot(evening);
	check("the queue does not take the session", count("SESSION "), 0);

	night_passes();
	W->disk_full = 0;
	const event_t next_day[] = { { 300, OFF, 0, 0, 0 } };
	boot(next_day);
	check("its snapshot goes after the next start", count("SESSION BLUS30001"), 1);
	check_within("nineteen minutes of twenty", number(line("SESSION ", 1, NULL), "BLUS30001 "), 1080, 1170);

	story("and has room again while another game runs, or as it is quit");
	static world_t before;
	int both = 0, again = 0;

	settled_console(3);
	memcpy(&before, W, sizeof(before));
	for(int quit = 0; quit < 2; quit++)
	{
		const event_t another[] = {
			{ 40, GAME, "BLUS30001", "Road Game", 0 },
			{ 1200, DISK_FULL, 0, 0, 1 },
			{ 1210, QUIT, 0, 0, 0 },
			{ 1300, GAME, "BLES40002", "Sky Game", 0 },
			{ quit ? 2500 : 1700, DISK_FULL, 0, 0, 0 },
			{ 2500, QUIT, 0, 0, 0 },
			{ 2800, OFF, 0, 0, 0 },
		};
		memcpy(W, &before, sizeof(before));
		boot(another);
		both += count("SESSION BLUS30001") == 1 && count("SESSION BLES40002") == 1;

		night_passes();
		boot(next_day);
		again += count("SESSION ") != 2 || count("DUPLICATE ") != 0;
	}
	check("the first game's snapshot goes that evening, and the second game's session", both, 2);
	check("neither goes again", again, 0);

	story("the disk is full at the start after a switch-off from the game");
	settled_console(3);

	const event_t cut_short[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 1240, OFF, 0, 0, 0 },
	};
	boot(cut_short);

	night_passes();
	W->disk_full = 1;
	const event_t full[] = { { 300, DISK_FULL, 0, 0, 0 }, { 400, OFF, 0, 0, 0 } };
	boot(full);
	check("the snapshot goes when there is room", count("SESSION BLUS30001"), 1);

	story("and has room again while another game runs");
	settled_console(3);
	boot(cut_short);

	night_passes();
	W->disk_full = 1;
	const event_t played_on[] = {
		{ 200, GAME, "BLES40002", "Sky Game", 0 },
		{ 600, DISK_FULL, 0, 0, 0 },
		{ 1300, QUIT, 0, 0, 0 },
		{ 1600, OFF, 0, 0, 0 },
	};
	boot(played_on);
	check("both go", count("SESSION BLUS30001") == 1 && count("SESSION BLES40002") == 1, 1);
}

static void a_damaged_queue(void)
{
	story("the queue on the disk is damaged, with a session behind the damage");
	settled_console(3);
	W->server = SERVER_DOWN;

	const event_t evening[] = {
		{ 40, GAME, "BLUS30001", "Road Game", 0 },
		{ 700, QUIT, 0, 0, 0 },
		{ 900, OFF, 0, 0, 0 },
	};
	boot(evening);

	file_t *queue = file_find(GOWITHME_QUEUE_FILE);
	const uint32_t damage = 2 * GOWITHME_BATCH_READ + 100;
	memmove(queue->data + damage + 1, queue->data, queue->size);
	memset(queue->data, 'x', damage);
	queue->data[damage] = '\n';
	queue->size += damage + 1;

	night_passes();
	W->server = SERVER_OK;
	const event_t next_day[] = { { 600, OFF, 0, 0, 0 } };
	boot(next_day);
	check("the session goes", count("SESSION BLUS30001"), 1);
	check("and the queue is empty", file_find(GOWITHME_QUEUE_FILE) == NULL, 1);
}

/* What the server has of the evening the power-cut stories play. */
static int sessions_taken(void)
{
	int n = 0;
	for(uint32_t i = 0; i < W->taken_count; i++) n += strcmp(W->taken[i].title, "BLUS30001") == 0;
	return n;
}

static int trophy_taken(void)
{
	for(uint32_t i = 0; i < W->known_count; i++)
		if(W->known[i].id == 9 && strcmp(W->known[i].set, "NPWR00003_00") == 0) return 1;
	return 0;
}

typedef struct
{
	int cuts, in_play;
	int lost_sessions, doubled_sessions, lost_trophies, lost_configs, lost_marks;
} cuts_t;

/* A start of the console from where the world stands, and the power cut at every
 * single disk change of it in turn. Whatever the moment, two quiet starts later
 * the server must have the session, once, and the trophy, and the console its
 * link. played: both are on the disk already when the start begins. */
static void cut_every_write(const event_t *events, int n, int played, cuts_t *c)
{
	static world_t before;
	const event_t quiet[] = { { 400, OFF, 0, 0, 0 } };

	memcpy(&before, W, sizeof(before));
	boot_with(events, n);

	for(uint32_t cut = 1, changes = W->changes; cut <= changes; cut++)
	{
		memcpy(W, &before, sizeof(before));
		W->dies_at = cut;
		boot_with(events, n);
		W->dies_at = 0;

		/* Before the session's first snapshot there is nothing of it to lose. */
		const int session = played || (count("GAME ") > 0 && when("POWER CUT", 1) - when("GAME ", 1) > 130);
		const int trophy = played || count("EARN ") > 0;

		night_passes();
		boot(quiet);
		night_passes();
		boot(quiet);

		if(session && sessions_taken() == 0) c->lost_sessions++;
		if(sessions_taken() > 1) c->doubled_sessions++;
		if(trophy && !trophy_taken()) c->lost_trophies++;
		if(!file_find(CONFIG)) c->lost_configs++;
		if(count("TROPHIES NPWR00001_00") || count("TROPHIES NPWR00002_00")) c->lost_marks++;
		c->cuts++;
		c->in_play += session;
	}
}

static void a_power_cut_at_every_write(void)
{
	const event_t evening[] = {
		{ 30, GAME, "BLUS30001", "Road Game", 0 },
		{ 330, EARN, "NPWR00003_00", 0, 9 },
		{ 700, QUIT, 0, 0, 0 },
		{ 900, OFF, 0, 0, 0 },
	};
	const event_t off_from_the_game[] = {
		{ 30, GAME, "BLUS30001", "Road Game", 0 },
		{ 330, EARN, "NPWR00003_00", 0, 9 },
		{ 700, OFF, 0, 0, 0 },
	};
	const event_t quiet[] = { { 400, OFF, 0, 0, 0 } };
	const int n = (int)(sizeof(evening) / sizeof(evening[0]));
	cuts_t c;

	story("a power cut at every disk write");
	memset(&c, 0, sizeof(c));

	/* During the evening itself. */
	settled_console(3);
	cut_every_write(evening, n, 0, &c);

	/* During the start that picks up after a switch-off from the game. */
	settled_console(3);
	boot(off_from_the_game);
	night_passes();
	cut_every_write(quiet, 1, 1, &c);

	/* During the start that sends an evening played offline, quit and switched off. */
	settled_console(3);
	W->server = SERVER_DOWN;
	boot(evening);
	W->server = SERVER_OK;
	night_passes();
	cut_every_write(quiet, 1, 1, &c);

	settled_console(3);
	W->server = SERVER_DOWN;
	boot(off_from_the_game);
	W->server = SERVER_OK;
	night_passes();
	cut_every_write(quiet, 1, 1, &c);

	check("the power is cut at many moments", c.cuts > 100 && c.in_play > 80, 1);
	check("no cut loses the session", c.lost_sessions, 0);
	check("none doubles it on the server", c.doubled_sessions, 0);
	check("none loses the trophy", c.lost_trophies, 0);
	check("none loses the console's link", c.lost_configs, 0);
	check("none makes the sets already sent go again", c.lost_marks, 0);
	if(getenv("SIM_LOG")) printf("  %d cuts, %d with a session to lose\n", c.cuts, c.in_play);
}

int main(void)
{
	W = mmap(NULL, sizeof(world_t), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
	if(W == MAP_FAILED) { perror("mmap"); return 2; }

	an_evening();
	switched_off_from_the_game();
	a_newly_linked_console();
	three_sets_in_one_game();
	a_game_started_as_the_console_comes_on();
	the_profile_is_renamed();
	an_update_from_a_build_without_marks();
	the_token_arrives_later();
	the_console_is_unlinked();
	more_sets_than_the_table_holds();
	the_server_is_away();
	the_server_asks_again();
	a_set_the_server_refuses();
	two_games_in_a_row();
	a_game_started_at_any_moment();
	a_game_that_changes_its_part();
	several_starts_in_a_row();
	a_game_started_again();
	the_profile_is_switched();
	a_game_quit_at_once();
	a_screen_that_keeps_changing();
	a_slow_network();
	a_console_short_of_memory();
	a_clock_that_runs_behind();
	a_config_cut_by_a_power_failure();
	a_game_that_loads();
	a_game_started_during_a_cycle();
	a_disk_that_does_not_read();
	a_file_the_plugin_does_not_know();
	a_clock_reset_after_its_trophies();
	a_config_that_comes_back();
	the_line_in_the_autostart();
	notifications_off();
	the_plugin_is_unloaded();
	an_answer_that_is_lost();
	sessions_an_earlier_version_left();
	the_network_comes_between_two_requests();
	a_snapshot_that_comes_back();
	a_clock_that_moves();
	no_network_all_evening();
	the_router_answers();
	a_full_disk();
	a_damaged_queue();
	a_power_cut_at_every_write();

	story("the same on a console whose vsh does not give a game's process");
	says_process = 0;
	an_evening();
	a_game_started_at_any_moment();
	a_game_that_changes_its_part();
	several_starts_in_a_row();
	the_profile_is_switched();
	a_screen_that_keeps_changing();

	story("the end");

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("the plugin's loop: OK\n");
	return 0;
}
