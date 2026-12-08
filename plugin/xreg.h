/* A string value from the system registry, /dev_flash2/etc/xRegistry.sys.
 *
 * Some consoles have a profile folder without its localusername file. The
 * registry may still name such a profile, under
 * /setting/user/<folder>/account/utf8name, and account.h reads it from here
 * when the file is missing. That key is not always the profile's name: a
 * profile may have none, and reActPSN writes its banner there for the profile
 * it activates.
 *
 * The file's layout, big-endian:
 *   - from 0x10, the key table: per key a u16, the key's length (u16), a type
 *     byte, the key's text and a terminator;
 *   - from 0x10000, the values: per value a u16, the offset of its key in the
 *     table (counted from 0x10), a u16, the value's length (u16), a type byte,
 *     the value and a terminator. A key offset of 0xCCDD ends the list.
 *
 * Reading goes through a callback so that the walk is tested on the host
 * (tests/xreg_test.c); a value is found by its key's text, never by a fixed
 * place in the file.
 */

#ifndef GOWITHME_XREG_H
#define GOWITHME_XREG_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"

#define GOWITHME_XREG_FILE        "/dev_flash2/etc/xRegistry.sys"
#define GOWITHME_XREG_KEYS        0x10
#define GOWITHME_XREG_VALUES      0x10000
#define GOWITHME_XREG_END         0xCCDD
#define GOWITHME_XREG_KEY_MAX     96
/* A registry holds a few thousand values; the cap only stops a damaged file. */
#define GOWITHME_XREG_MAX_ENTRIES 16384

/* Reads len bytes at offset; returns how many it read. */
typedef uint32_t (*gowithme_xreg_read_t)(void *ctx, uint64_t offset, void *buf, uint32_t len);

static unsigned gowithme_xreg_u16(const unsigned char *p)
{
	return ((unsigned)p[0] << 8) | p[1];
}

/* The value of key, as text, into out. Returns 1 when found and not empty. */
static int gowithme_xreg_string(gowithme_xreg_read_t read, void *ctx, uint64_t size,
                                const char *key, char *out, size_t out_size)
{
	const size_t key_len = gowithme_strlen(key);
	uint64_t at = GOWITHME_XREG_VALUES;

	if(!out_size || key_len >= GOWITHME_XREG_KEY_MAX) return 0;
	out[0] = 0;

	for(int n = 0; n < GOWITHME_XREG_MAX_ENTRIES && at + 9 <= size; n++)
	{
		unsigned char head[9];
		if(read(ctx, at, head, 9) != 9) return 0;

		const unsigned key_at = gowithme_xreg_u16(head + 2);
		const unsigned len = gowithme_xreg_u16(head + 6);
		const uint64_t value_at = at + 9;

		if(key_at == GOWITHME_XREG_END) return 0;

		unsigned char key_head[2];
		const uint64_t key_entry = GOWITHME_XREG_KEYS + (uint64_t)key_at;
		if(read(ctx, key_entry + 2, key_head, 2) == 2 && gowithme_xreg_u16(key_head) == key_len)
		{
			char text[GOWITHME_XREG_KEY_MAX];
			if(read(ctx, key_entry + 5, text, (uint32_t)key_len) == key_len &&
			   gowithme_strncmp(text, key, key_len) == 0)
			{
				uint32_t take = len < out_size - 1 ? len : (uint32_t)(out_size - 1);
				if(value_at + take > size || read(ctx, value_at, out, take) != take) take = 0;
				out[take] = 0;
				return out[0] != 0;
			}
		}

		at = value_at + len + 1;
	}

	return 0;
}

/* Whether the text of len bytes at s starts with word. */
static int gowithme_xreg_starts(const char *s, size_t len, const char *word)
{
	const size_t n = gowithme_strlen(word);
	return len >= n && gowithme_strncmp(s, word, n) == 0;
}

/* Whether the text of len bytes at s is word. */
static int gowithme_xreg_is(const char *s, size_t len, const char *word)
{
	return gowithme_strlen(word) == len && gowithme_xreg_starts(s, len, word);
}

/* What the installer's report shows of the keys under prefix
 * ("/setting/user/"), a line "key = value" each, into out: which profile
 * signs in by default, which did last and which was created last
 * (defaultLoginUserId, lastLoginUserId, lastCreatedUserId) and a profile's
 * name, avatar and whether it is on (account/utf8name, avatarurl, enable),
 * text as it is and other types as hex. Of the prefix's other keys of its own
 * (restoreSignInPassword among them), a profile's other account/ keys and its
 * npaccount/ ones, which hold the PSN sign-in id and password, only whether
 * each is set. The rest (other services' sign-ins, the birth date, settings)
 * is left out. Returns how many lines were written; when a line does not fit,
 * the list ends with "...". */
static int gowithme_xreg_list(gowithme_xreg_read_t read, void *ctx, uint64_t size,
                              const char *prefix, char *out, size_t out_size)
{
	static const char hex[] = "0123456789abcdef";
	static const char cut[] = "...\n";
	const size_t prefix_len = gowithme_strlen(prefix);
	size_t used = 0;
	uint64_t at = GOWITHME_XREG_VALUES;
	int lines = 0;

	if(out_size < sizeof(cut)) { if(out_size) out[0] = 0; return 0; }
	out[0] = 0;

	for(int n = 0; n < GOWITHME_XREG_MAX_ENTRIES && at + 9 <= size; n++)
	{
		unsigned char head[9];
		if(read(ctx, at, head, 9) != 9) break;

		const unsigned key_at = gowithme_xreg_u16(head + 2);
		const unsigned len = gowithme_xreg_u16(head + 6);
		const unsigned type = head[8];
		const uint64_t value_at = at + 9;

		if(key_at == GOWITHME_XREG_END) break;
		at = value_at + len + 1;

		unsigned char key_head[2];
		const uint64_t key_entry = GOWITHME_XREG_KEYS + (uint64_t)key_at;
		if(read(ctx, key_entry + 2, key_head, 2) != 2) continue;
		const unsigned key_len = gowithme_xreg_u16(key_head);
		if(key_len < prefix_len || key_len >= GOWITHME_XREG_KEY_MAX) continue;

		char key[GOWITHME_XREG_KEY_MAX];
		if(read(ctx, key_entry + 5, key, key_len) != key_len || gowithme_strncmp(key, prefix, prefix_len) != 0)
			continue;
		key[key_len] = 0;

		/* Below the prefix: a key of its own, or a profile's folder and then
		 * the key's branch. */
		const char *rest = key + prefix_len;
		const size_t rest_len = key_len - prefix_len;
		size_t slash = 0;
		while(slash < rest_len && rest[slash] != '/') slash++;
		int whole;
		if(slash == rest_len)
			whole = gowithme_xreg_is(rest, rest_len, "defaultLoginUserId") ||
			        gowithme_xreg_is(rest, rest_len, "lastLoginUserId") ||
			        gowithme_xreg_is(rest, rest_len, "lastCreatedUserId");
		else
		{
			const char *branch = rest + slash + 1;
			const size_t branch_len = rest_len - slash - 1;
			if(gowithme_xreg_starts(branch, branch_len, "account/"))
				whole = gowithme_xreg_is(branch, branch_len, "account/utf8name") ||
				        gowithme_xreg_is(branch, branch_len, "account/avatarurl") ||
				        gowithme_xreg_is(branch, branch_len, "account/enable");
			else if(gowithme_xreg_starts(branch, branch_len, "npaccount/")) whole = 0;
			else continue;
		}

		unsigned char value[GOWITHME_XREG_KEY_MAX];
		const unsigned take = len < sizeof(value) ? len : (unsigned)sizeof(value);
		if(value_at + take > size || read(ctx, value_at, value, take) != take) continue;

		char line[GOWITHME_XREG_KEY_MAX * 3 + 8];
		size_t n_line = 0;
		for(unsigned i = 0; i < key_len; i++) line[n_line++] = key[i];
		line[n_line++] = ' '; line[n_line++] = '='; line[n_line++] = ' ';
		if(!whole)
		{
			int set = 0;
			for(unsigned i = 0; i < take; i++) set |= value[i];
			for(const char *s = set ? "set" : "empty"; *s; s++) line[n_line++] = *s;
		}
		else for(unsigned i = 0; i < take && n_line < sizeof(line) - 3; i++)
		{
			if(type == 2)
			{
				if(!value[i]) break;
				line[n_line++] = value[i] == '\n' || value[i] == '\r' ? ' ' : (char)value[i];
			}
			else { line[n_line++] = hex[value[i] >> 4]; line[n_line++] = hex[value[i] & 15]; }
		}
		line[n_line++] = '\n';

		if(used + n_line + sizeof(cut) > out_size)
		{
			for(size_t i = 0; cut[i]; i++) out[used++] = cut[i];
			out[used] = 0;
			break;
		}
		for(size_t i = 0; i < n_line; i++) out[used++] = line[i];
		out[used] = 0;
		lines++;
	}

	return lines;
}

/* The registry key of a profile's name; dir is its eight-digit folder. */
static void gowithme_xreg_username_key(char *out, size_t out_size, const char *dir)
{
	char *p = out;
	const char *end = out + out_size;
	const char *parts[] = { "/setting/user/", dir, "/account/utf8name" };

	for(size_t i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
		for(const char *s = parts[i]; *s && p < end - 1; s++) *p++ = *s;
	*p = 0;
}

/* Turns a registry name into a profile's name, in place: trailing spaces go,
 * and reActPSN's own banner, which it writes over the name of the profile it
 * activates ("reActPSN v2.0 14rif 0edat" padded with spaces), is no name.
 * Returns whether a name is left. */
static int gowithme_xreg_profile_name(char *name)
{
	size_t n = 0;
	while(name[n]) n++;
	while(n && name[n - 1] == ' ') name[--n] = 0;

	const char *banner = "reActPSN";
	size_t i = 0;
	while(banner[i] && name[i] == banner[i]) i++;
	if(!banner[i]) name[0] = 0;

	return name[0] != 0;
}

#endif /* GOWITHME_XREG_H */
