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
  * firmware and cfw are from system.h: the server shows them to support even if the
  * plugin never gets in touch. Empty ones are not sent. */
int pair_start(const settings_t *server, const char *device, const char *console_id,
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

#endif /* GOWITHME_NET_H */
