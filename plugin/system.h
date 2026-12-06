/* What is installed on the console: firmware and payload, for the system field in the heartbeat.
 *
 * The site shows this in parentheses next to the console: "(4.92, PS3HEN 3.5.0)", as for
 * Switch and PS5, and support reads a report by this string. We read exactly as
 * vsh_menu from webMAN MOD does, on whose skeleton the plugin is built
 * (_Projects_/vsh_menu/include/sys_info.h):
 *
 * - firmware: syscall 387 (platform info): the first word, written
 *   in hex ("4092000"), gives "4.92" from the first, third and fourth
 *   digits;
 * - payload: Cobra syscall 8: 0x7000 says whether it is there at all,
 *   0x1337 returns 0x1337 on PS3HEN, 0x7FFF returns 0x666 on Mamba; the version is
 *   0x1339 on HEN, 0x7001 on Cobra and Mamba. On HEN it is three nibbles, 0x0MmP
 *   (HEN_REV in its sources: 0x0311 is 3.1.1, 0x0360 is 3.6.0), and we write
 *   it the way HEN names its releases, not the way vsh_menu does ("3.11").
 *
 * What we could not read we do not send: the server simply does not show an empty field.
 * CFW build names (Evilnat, Rebug) are not visible from here, and we do not guess them.
 *
 * The console's name ("PS3-123", Settings > System Settings > System Name) goes
 * next to them, as deviceName at the heartbeat's body level. It comes from vsh,
 * not from a syscall, so main.c reads it, where getNIDfunc lives.
 *
 * Formatting is separate from syscalls and is covered by a host test
 * (tests/system_test.c).
 */

#ifndef GOWITHME_SYSTEM_H
#define GOWITHME_SYSTEM_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

static char gowithme_hex_digit(unsigned v)
{
	v &= 0xF;
	return (char)(v < 10 ? '0' + v : 'A' + (v - 10));
}

/* A number in hex, without leading zeros, like "%X". */
static size_t gowithme_hex(char *out, size_t out_size, uint32_t v)
{
	char tmp[8];
	size_t n = 0, i;

	do { tmp[n++] = gowithme_hex_digit(v); v >>= 4; } while(v && n < sizeof(tmp));
	if(n >= out_size) return 0;
	for(i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
	out[n] = 0;
	return n;
}

/* "4.92" from the platform info word; an empty string if it does not look like a version. */
static void gowithme_firmware_text(char *out, size_t out_size, uint32_t firmware_version)
{
	char hex[9];

	if(out_size) out[0] = 0;
	if(out_size < 5 || gowithme_hex(hex, sizeof(hex), firmware_version) < 4) return;

	out[0] = hex[0];
	out[1] = '.';
	out[2] = hex[2];
	out[3] = hex[3];
	out[4] = 0;
}

/* Appends a number in hex and, if asked, a dot before it. */
static char *gowithme_hex_part(char *p, const char *end, int dot, uint32_t v)
{
	char num[9];

	if(dot && p < end - 1) *p++ = '.';
	if(gowithme_hex(num, sizeof(num), v))
		for(const char *q = num; *q && p < end - 1; q++) *p++ = *q;

	*p = 0;
	return p;
}

/* "PS3HEN 3.5.0", "Cobra 8.4", "Mamba 8.4". On HEN three nibbles make three numbers.
 * On Cobra and Mamba it is as in vsh_menu: the low nibble instead of a byte if
 * it is zero. */
static void gowithme_payload_text(char *out, size_t out_size, int hen, int mamba, uint16_t version)
{
	const char *name = hen ? "PS3HEN" : mamba ? "Mamba" : "Cobra";
	char *p = out;
	const char *end = out + out_size;

	if(!out_size) return;
	out[0] = 0;

	while(*name && p < end - 1) *p++ = *name++;
	if(p < end - 1) *p++ = ' ';

	p = gowithme_hex_part(p, end, 0, (uint32_t)(version >> 8));

	if(hen)
	{
		p = gowithme_hex_part(p, end, 1, (uint32_t)((version >> 4) & 0xF));
		gowithme_hex_part(p, end, 1, (uint32_t)(version & 0xF));
	}
	else gowithme_hex_part(p, end, 1, (version & 0xF) ? (uint32_t)(version & 0xFF)
	                                                  : (uint32_t)((version >> 4) & 0xF));
}

/* The server keeps 64 characters of the name; we keep as many bytes, cut at a whole
 * character. */
#define GOWITHME_SYS_NAME_MAX 64

/* The name as the setting gave it, into the field: cut to size at a whole
 * character, and nothing at all if it is only spaces. */
static void gowithme_name_text(char *out, size_t out_size, const char *raw)
{
	size_t n = 0;
	const char *q;

	if(!out_size) return;

	for(; n + 1 < out_size && raw[n]; n++) out[n] = raw[n];
	out[n] = 0;
	if(raw[n]) gowithme_utf8_trim(out, out + n);

	for(q = out; *q == ' '; q++) ;
	if(!*q) out[0] = 0;
}

#ifndef GOWITHME_HOST_TEST

#include <sys/syscall.h>

static char gowithme_sys_name[GOWITHME_SYS_NAME_MAX];
static char gowithme_sys_firmware[8];
static char gowithme_sys_cfw[24];

/* Once at startup: firmware and payload do not change while running. */
static void gowithme_system_read(void)
{
	/* How many words the kernel writes is not known exactly, so we take a margin.
	 * A static array: a stack initializer would turn into a call to
	 * memset, and libc is not linked into the plugin. Single call, at startup. */
	static uint32_t info[16];
	{
		system_call_1(387, (uint64_t)(uint32_t)info);
		if((int32_t)p1 == 0)
			gowithme_firmware_text(gowithme_sys_firmware, sizeof(gowithme_sys_firmware), info[0]);
	}

	uint32_t probe = 0x99999999;
	{ system_call_2(8, 0x7000, (uint64_t)(uint32_t)&probe); }
	if(probe == 0x99999999) return;   /* no payload: nothing to talk about */

	int hen, mamba;
	{ system_call_1(8, 0x1337); hen = ((int)p1 == 0x1337); }
	{ system_call_1(8, 0x7FFF); mamba = ((int)p1 == 0x666); }

	uint16_t version = 0;
	if(hen) { system_call_1(8, 0x1339); version = (uint16_t)(int)p1; }
	else    { system_call_2(8, 0x7001, (uint64_t)(uint32_t)&version); }

	gowithme_payload_text(gowithme_sys_cfw, sizeof(gowithme_sys_cfw), hen, mamba, version);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_SYSTEM_H */
