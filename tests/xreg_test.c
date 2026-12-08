/* xreg.h: a registry value found by its key's text, in a file laid out as
 * xRegistry.sys is. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "xreg.h"

static unsigned char reg[0x10000 + 4096];
static size_t keys_end, values_end;

static void put16(unsigned char *p, unsigned v) { p[0] = (unsigned char)(v >> 8); p[1] = (unsigned char)v; }

/* Adds a key to the table; returns its offset from 0x10. */
static unsigned add_key(const char *key)
{
	const unsigned at = (unsigned)(keys_end - GOWITHME_XREG_KEYS);
	const size_t len = strlen(key);
	put16(reg + keys_end, 0xABCD);
	put16(reg + keys_end + 2, (unsigned)len);
	reg[keys_end + 4] = 0x0A;
	memcpy(reg + keys_end + 5, key, len);
	reg[keys_end + 5 + len] = 0;
	keys_end += 6 + len;
	return at;
}

static void add_value(unsigned key_at, unsigned char type, const void *value, unsigned len)
{
	put16(reg + values_end, 0);
	put16(reg + values_end + 2, key_at);
	put16(reg + values_end + 4, 0);
	put16(reg + values_end + 6, len);
	reg[values_end + 8] = type;
	memcpy(reg + values_end + 9, value, len);
	reg[values_end + 9 + len] = 0;
	values_end += 10 + len;
}

static void finish(void)
{
	put16(reg + values_end, 0xAABB);
	put16(reg + values_end + 2, GOWITHME_XREG_END);
	values_end += 4;
}

static uint32_t read_buf(void *ctx, uint64_t offset, void *buf, uint32_t len)
{
	const size_t size = *(const size_t *)ctx;
	if(offset >= size) return 0;
	if(offset + len > size) len = (uint32_t)(size - offset);
	memcpy(buf, reg + offset, len);
	return len;
}

static void reset(void)
{
	memset(reg, 0, sizeof(reg));
	keys_end = GOWITHME_XREG_KEYS;
	values_end = GOWITHME_XREG_VALUES;
}

int main(void)
{
	char out[64], key[GOWITHME_XREG_KEY_MAX];
	size_t size;

	gowithme_xreg_username_key(key, sizeof(key), "00000001");
	assert(strcmp(key, "/setting/user/00000001/account/utf8name") == 0);

	reset();
	const unsigned lang = add_key("/setting/system/language");
	const unsigned other = add_key("/setting/user/00000002/account/utf8name");
	const unsigned mine = add_key("/setting/user/00000001/account/utf8name");
	const int one = 1;
	add_value(lang, 1, &one, 4);
	add_value(other, 2, "Somebody", 8);
	add_value(mine, 2, "Alex", 4);   /* four bytes, like an integer */
	finish();
	size = values_end;

	assert(gowithme_xreg_string(read_buf, &size, size, key, out, sizeof(out)));
	assert(strcmp(out, "Alex") == 0);

	/* A profile the registry does not name. */
	gowithme_xreg_username_key(key, sizeof(key), "00000003");
	assert(!gowithme_xreg_string(read_buf, &size, size, key, out, sizeof(out)));
	assert(out[0] == 0);

	/* A value longer than the buffer is cut, and terminated. */
	gowithme_xreg_username_key(key, sizeof(key), "00000002");
	char small[5];
	assert(gowithme_xreg_string(read_buf, &size, size, key, small, sizeof(small)));
	assert(strcmp(small, "Some") == 0);

	/* The report's lines: the login ids straight under the prefix and a
	 * profile's name, avatar and whether it is on, text as is and the rest as
	 * hex; of the prefix's other keys, a profile's other account/ keys and its
	 * npaccount/ ones only whether each is set; nothing else. */
	reset();
	const unsigned char user1[4] = { 0, 0, 0, 1 }, flags[4] = { 0, 0, 1, 0xAB };
	add_value(add_key("/setting/system/language"), 1, flags, 4);
	add_value(add_key("/setting/user/defaultLoginUserId"), 1, user1, 4);
	add_value(add_key("/setting/user/lastLoginUserId"), 1, user1, 4);
	add_value(add_key("/setting/user/restoreSignInPassword"), 2, "pa55word", 8);
	add_value(add_key("/setting/user/00000001/account/utf8name"), 2, "Alex", 4);
	add_value(add_key("/setting/user/00000001/account/enable"), 1, user1, 4);
	add_value(add_key("/setting/user/00000001/account/avatarurl"), 2, "/dev_flash/a.png", 16);
	add_value(add_key("/setting/user/00000001/account/ticket"), 2, "s3cr3t", 6);
	add_value(add_key("/setting/user/00000001/npaccount/loginid"), 2, "alex@example.com", 16);
	add_value(add_key("/setting/user/00000001/npaccount/password"), 2, "", 0);
	add_value(add_key("/setting/user/00000001/ytaccount/password"), 2, "hunter2", 7);
	add_value(add_key("/setting/user/00000001/npguest/birth"), 1, flags, 4);
	add_value(add_key("/setting/user/00000001/theme/color"), 1, flags, 4);
	add_value(add_key("/setting/user/00000001/accounts"), 2, "x", 1);
	finish();
	size = values_end;
	char list[512];
	assert(gowithme_xreg_list(read_buf, &size, size, "/setting/user/", list, sizeof(list)) == 9);
	assert(strcmp(list, "/setting/user/defaultLoginUserId = 00000001\n"
	                    "/setting/user/lastLoginUserId = 00000001\n"
	                    "/setting/user/restoreSignInPassword = set\n"
	                    "/setting/user/00000001/account/utf8name = Alex\n"
	                    "/setting/user/00000001/account/enable = 00000001\n"
	                    "/setting/user/00000001/account/avatarurl = /dev_flash/a.png\n"
	                    "/setting/user/00000001/account/ticket = set\n"
	                    "/setting/user/00000001/npaccount/loginid = set\n"
	                    "/setting/user/00000001/npaccount/password = empty\n") == 0);
	assert(!strstr(list, "alex@") && !strstr(list, "hunter2") && !strstr(list, "s3cr3t") &&
	       !strstr(list, "pa55word"));
	/* A list that does not fit ends with "...". */
	char tight[60];
	assert(gowithme_xreg_list(read_buf, &size, size, "/setting/user/", tight, sizeof(tight)) == 1);
	assert(strcmp(tight, "/setting/user/defaultLoginUserId = 00000001\n...\n") == 0);
	char tiny[4];
	assert(gowithme_xreg_list(read_buf, &size, size, "/setting/user/", tiny, sizeof(tiny)) == 0 && tiny[0] == 0);
	/* A file cut short in the middle of the values ends the walk quietly. */
	size = GOWITHME_XREG_VALUES + 20;
	gowithme_xreg_username_key(key, sizeof(key), "00000001");
	assert(!gowithme_xreg_string(read_buf, &size, size, key, out, sizeof(out)));

	/* An empty value is not a name. */
	reset();
	add_value(add_key("/setting/user/00000001/account/utf8name"), 2, "", 0);
	finish();
	size = values_end;
	assert(!gowithme_xreg_string(read_buf, &size, size, key, out, sizeof(out)));

	/* Trailing spaces go; reActPSN's banner is no name. */
	char padded[] = "skyrunner   ";
	assert(gowithme_xreg_profile_name(padded) && strcmp(padded, "skyrunner") == 0);
	char banner[] = "reActPSN v2.0 14rif 0edat       ";
	assert(!gowithme_xreg_profile_name(banner) && banner[0] == 0);
	char spaces[] = "   ";
	assert(!gowithme_xreg_profile_name(spaces));
	char near[] = "reAct";
	assert(gowithme_xreg_profile_name(near) && strcmp(near, "reAct") == 0);

	printf("xreg: OK\n");
	return 0;
}
