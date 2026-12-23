/* Name of the console's local profile: the account field in the protocol.
 *
 * Order of detection:
 *   1. the value from gowithme.club.cfg, if set explicitly: it always wins;
 *   2. the current profile through vsh (xusers()->GetCurrentUserNumber());
 *   3. the only profile on the console, from the file system.
 *
 * A profile's name is its folder's localusername file, or the system registry
 * where that file is missing (xreg.h).
 *
 * The second step matters for consoles with several profiles: different
 * people may play, and by the protocol account is the key that ties a session to a person.
 * A fixed name in the config on such a console is simply wrong.
 *
 * The name is determined when a session starts, not once at load:
 * the profile can be switched without rebooting the console.
 */

#ifndef GOWITHME_ACCOUNT_H
#define GOWITHME_ACCOUNT_H

#include <cell/cell_fs.h>
#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "json.h"
#include "xreg.h"

#define GOWITHME_HOME_DIR    "/dev_hdd0/home"
#define GOWITHME_ACCOUNT_MAX 64

/* Index of GetCurrentUserNumber in the xusers method table. */
#define GOWITHME_XUSERS_CURRENT_USER 12

/* Number of the current profile, 0 if it could not be determined. */
static int gowithme_current_user_number(void)
{
	void **(*xusers)(void) = getNIDfunc("xsetting", 0xCC56EB2D);
	if(!xusers) return 0;

	void **iface = xusers();
	if(!iface) return 0;

	int32_t (*GetCurrentUserNumber)(void) =
		(int32_t (*)(void))iface[GOWITHME_XUSERS_CURRENT_USER];
	if(!GetCurrentUserNumber) return 0;

	int32_t n = GetCurrentUserNumber();
	return (n > 0) ? (int)n : 0;
}

/* A profile directory is named with eight digits, with leading zeros. */
static void gowithme_user_dir(char *out, size_t out_size, int user)
{
	char digits[9];

	for(int i = 7; i >= 0; i--) { digits[i] = (char)('0' + (user % 10)); user /= 10; }
	digits[8] = 0;

	gowithme_copy_str(out, out_size, digits);
}

/* Reading the registry for xreg.h: by offset, through the descriptor in ctx. */
static uint32_t gowithme_xreg_read_fd(void *ctx, uint64_t offset, void *buf, uint32_t len)
{
	const int fd = *(const int *)ctx;
	uint64_t pos = 0, got = 0;

	if(cellFsLseek(fd, (int64_t)offset, CELL_FS_SEEK_SET, &pos) != CELL_FS_SUCCEEDED) return 0;
	if(cellFsRead(fd, buf, len, &got) != CELL_FS_SUCCEEDED) return 0;
	return (uint32_t)got;
}

/* The profile's name from the registry, for a folder without localusername.
 * The walk reads the file entry by entry, and status.h asks for the name every
 * cycle, so the answer for the last folder is kept: a rename shows after the
 * next start, as with the console's name. */
static int gowithme_registry_username(const char *dir, char *out, size_t out_size)
{
	static char cached_dir[16], cached_name[GOWITHME_ACCOUNT_MAX];
	static int cached = 0;

	if(!cached || gowithme_strcmp(cached_dir, dir) != 0)
	{
		char key[GOWITHME_XREG_KEY_MAX];
		CellFsStat st;
		int fd;

		cached_name[0] = 0;
		gowithme_xreg_username_key(key, sizeof(key), dir);
		if(cellFsStat(GOWITHME_XREG_FILE, &st) == CELL_FS_SUCCEEDED &&
		   cellFsOpen(GOWITHME_XREG_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) == CELL_FS_SUCCEEDED)
		{
			gowithme_xreg_string(gowithme_xreg_read_fd, &fd, st.st_size, key, cached_name, sizeof(cached_name));
			cellFsClose(fd);
		}
		gowithme_utf8_trim(cached_name, cached_name + gowithme_strlen(cached_name));
		gowithme_xreg_profile_name(cached_name);
		gowithme_copy_str(cached_dir, sizeof(cached_dir), dir);
		cached = 1;
	}

	gowithme_copy_str(out, out_size, cached_name);
	return out[0] != 0;
}

/* The profile's name: its localusername file, or the registry where the file
 * is missing or empty. */
static int gowithme_read_localusername(const char *dir, char *out, size_t out_size)
{
	char path[128];
	char *p = path;
	const char *end = path + sizeof(path);
	int fd;
	uint64_t got = 0;

	p = gowithme_lit(p, end, GOWITHME_HOME_DIR "/");
	p = gowithme_lit(p, end, dir);
	gowithme_lit(p, end, "/localusername");

	if(cellFsOpen(path, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED)
		return gowithme_registry_username(dir, out, out_size);

	int ret = cellFsRead(fd, out, out_size - 1, &got);
	cellFsClose(fd);

	if(ret != CELL_FS_SUCCEEDED || got == 0) return gowithme_registry_username(dir, out, out_size);

	out[got] = 0;

	/* The file may end with a newline. */
	for(size_t i = 0; i < (size_t)got; i++)
		if(out[i] == '\n' || out[i] == '\r') { out[i] = 0; break; }

	/* A name longer than the buffer is cut by bytes, leaving no half a character at the end. */
	gowithme_utf8_trim(out, out + gowithme_strlen(out));

	return out[0] ? 1 : gowithme_registry_username(dir, out, out_size);
}

/* Fallback without vsh: if the console has exactly one profile, it is the current one. */
static int gowithme_account_single(char *out, size_t out_size)
{
	int fd;
	CellFsDirent ent;
	uint64_t nread = 0;
	char found[GOWITHME_ACCOUNT_MAX];
	int profiles = 0;

	if(cellFsOpendir(GOWITHME_HOME_DIR, &fd) != CELL_FS_SUCCEEDED) return 0;

	while(cellFsReaddir(fd, &ent, &nread) == CELL_FS_SUCCEEDED && nread)
	{
		if(ent.d_name[0] < '0' || ent.d_name[0] > '9') continue; /* . .. and the like */

		char name[GOWITHME_ACCOUNT_MAX];
		if(!gowithme_read_localusername(ent.d_name, name, sizeof(name))) continue;

		profiles++;
		if(profiles == 1) gowithme_copy_str(found, sizeof(found), name);
	}

	cellFsClosedir(fd);

	if(profiles != 1) return 0; /* can't guess */

	gowithme_copy_str(out, out_size, found);
	return 1;
}

/* The name of the profile with this number, 0 if vsh did not say whose it is.
 * Returns 1 if the name was determined. */
static int gowithme_account_of(int user, char *out, size_t out_size)
{
	out[0] = 0;

	if(user)
	{
		char dir[16];
		gowithme_user_dir(dir, sizeof(dir), user);
		if(gowithme_read_localusername(dir, out, out_size)) return 1;
	}

	return gowithme_account_single(out, out_size);
}

/* The same for whoever is in now. */
static int gowithme_account_detect(char *out, size_t out_size)
{
	return gowithme_account_of(gowithme_current_user_number(), out, out_size);
}

#endif /* GOWITHME_ACCOUNT_H */
