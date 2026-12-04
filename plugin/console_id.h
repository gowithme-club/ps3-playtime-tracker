/* Anonymous console identifier: the consoleId field in the heartbeat.
 *
 * The server counts per device. A console that was connected again
 * (after reinstalling the plugin, a reset or unlinking on the site) is recognized by this
 * field, and the server returns its previous device with its history instead of
 * creating a second one, where the same evenings would be counted again.
 *
 * The source is the open PSID: syscall 872, sixteen bytes, as webMAN MOD
 * reads it (include/feat/idps.h). What goes to the server is not the PSID but the first
 * sixteen bytes of SHA-256 of a string with a fixed prefix: 32 lowercase
 * hex characters, like the PS5 and Switch trackers. The PSID itself never
 * leaves the console, and cannot be recovered from the hash. The plugin does not read the IDPS at all.
 *
 * If it could not be read or came back all zeros, there is no field in the heartbeat. The identifier is
 * not written to status.txt.
 *
 * The string from the PSID is computed separately from the syscall and is covered by a
 * host test (tests/console_id_test.c).
 */

#ifndef GOWITHME_CONSOLE_ID_H
#define GOWITHME_CONSOLE_ID_H

#include <stdint.h>
#include <stddef.h>

#include "sha256.h"

#define GOWITHME_PSID_SIZE 16

/* 32 characters and a terminator. */
#define GOWITHME_CONSOLE_ID_LEN 33

/* Must not change: with another prefix every console becomes new to the server. */
#define GOWITHME_CONSOLE_ID_SEED "gowithme.club/ps3-console/v1:"

/* The PSID is taken byte by byte, in the order it lies in memory: the string
 * must not depend on the byte order in a word. Returns 1 if the
 * identifier was obtained; otherwise out is an empty string. */
static int gowithme_console_id_text(char out[GOWITHME_CONSOLE_ID_LEN],
                                    const uint8_t psid[GOWITHME_PSID_SIZE])
{
	static const char hex[] = "0123456789abcdef";
	uint8_t seed[sizeof(GOWITHME_CONSOLE_ID_SEED) - 1 + GOWITHME_PSID_SIZE * 2];
	uint8_t digest[GOWITHME_SHA256_SIZE];
	uint8_t any = 0;
	size_t n = 0, i;

	out[0] = 0;

	for(i = 0; i < GOWITHME_PSID_SIZE; i++) any |= psid[i];
	if(!any) return 0;

	for(const char *p = GOWITHME_CONSOLE_ID_SEED; *p; p++) seed[n++] = (uint8_t)*p;

	for(i = 0; i < GOWITHME_PSID_SIZE; i++)
	{
		seed[n++] = (uint8_t)hex[psid[i] >> 4];
		seed[n++] = (uint8_t)hex[psid[i] & 0xF];
	}

	gowithme_sha256(seed, n, digest);

	for(i = 0; i < 16; i++)
	{
		out[i * 2]     = hex[digest[i] >> 4];
		out[i * 2 + 1] = hex[digest[i] & 0xF];
	}
	out[32] = 0;

	return 1;
}

#ifndef GOWITHME_HOST_TEST

#include <sys/syscall.h>

static char gowithme_console_id[GOWITHME_CONSOLE_ID_LEN];

/* Once at startup: the identifier does not change while running. */
static void gowithme_console_id_read(void)
{
	/* Two words, as in webMAN: the kernel writes sixteen bytes to this address.
	 * The array is static: no initializer on the stack, as in system.h. */
	static uint64_t psid[2];

	system_call_1(872, (uint64_t)(uint32_t)psid);

	if((int32_t)p1 == 0)
		gowithme_console_id_text(gowithme_console_id, (const uint8_t *)psid);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_CONSOLE_ID_H */
