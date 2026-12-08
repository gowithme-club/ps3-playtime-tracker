/* Pairing a console by code: the server issues a six-digit code and a secret, the person
  * enters the code on the site, and the installer asks every few seconds whether it was
  * entered. The secret becomes the plugin's key.
 *
  * Contract: the server's docs/ingest-api-v1-client.md: POST /ingest/v1/pair and
  * /ingest/v1/pair/poll, plain HTTP.
 */

#ifndef GOWITHME_NET_H
#define GOWITHME_NET_H

#include <stddef.h>

#include "files.h"

/* The network comes up once per launch. */
void net_open(void);
void net_close(void);

/* Whether the console has a network address. */
int net_connected(void);

typedef struct
{
	char code[8];
	char secret[96];
	int interval;           /* seconds between polls */
} pairing_t;

/* HTTP status of the reply (200: code issued) or a negative network error code.
  * profile: the profile open on the console, which becomes the profile of whoever
  * enters the code. firmware and cfw are from system.h: the server shows them to
  * support even if the plugin never gets in touch. Empty ones are not sent. */
int pair_start(const settings_t *server, const char *device, const char *profile, const char *console_id,
               const char *firmware, const char *cfw, pairing_t *out);

typedef enum
{
	POLL_PENDING,           /* code not entered yet */
	POLL_PAIRED,            /* entered: the secret is now the key */
	POLL_EXPIRED,           /* code expired or already used */
	POLL_UNREACHABLE        /* the server could not be reached */
} poll_t;

/* profile_url: the owner's page, if the server named it. */
poll_t pair_poll(const settings_t *server, const char *secret, char *profile_url, size_t size);

/* What the server says to a linked console about the profile open on it
  * (docs/ingest-api-v1-client.md, the heartbeat's reply). */
typedef struct
{
	char profile_url[192];  /* that person's page; empty while there is none */
	int unclaimed;          /* the profile belongs to nobody on the site */
	char code[8];           /* six digits that link it, when unclaimed */
	int recorded;           /* the three numbers below are the server's */
	unsigned seconds;       /* played on this console */
	int games, trophies;
	char latest[16];        /* the newest release; empty while unknown */
} console_reply_t;

/* A heartbeat with nobody playing, sent with the console's key; account is the
  * profile open on the console, as the plugin names it, account_id its id, and
  * profiles every profile on the console (count < 0: no list, bodies.h). HTTP
  * status or a negative network error code. */
int console_heartbeat(const settings_t *server, const char *account, const char *account_id,
                      const console_profile_t *profiles, int count, const char *console_id,
                      const char *firmware, const char *cfw, console_reply_t *out);

#define UPDATE_NOTES     4
#define UPDATE_NOTE_MAX  208
#define UPDATE_SIZE_MAX  (8u * 1024 * 1024)

/* A newer release as the server passes it on from GitHub: the console speaks
  * plain HTTP only. */
typedef struct
{
	char version[16];
	char notes[UPDATE_NOTES][UPDATE_NOTE_MAX];  /* what changed, in English */
	int note_count;
	unsigned size;          /* of the update file */
	char sha256[65];        /* of the update file, hex */
} update_t;

/* 200 when a release newer than from waits, 404 when none does. */
int update_check(const settings_t *server, const char *from, update_t *out);

/* The update file, whole, in a malloc buffer of update->size bytes. 200 or an error. */
int update_fetch(const settings_t *server, const update_t *update, unsigned char **data);

/* The report a player sends from help (bodies.h), with the console's key. 200
  * with the short code support asks for in code (a report sent minutes before
  * gives its own code back), else the HTTP status or a negative network error
  * code. */
int report_send(const settings_t *server, const char *json, char *code, size_t size);

#endif /* GOWITHME_NET_H */
