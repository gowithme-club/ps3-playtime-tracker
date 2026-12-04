/* Self-registration in the autostart.
 *
 * The only installation step where a person had to edit a system
 * file by hand is the line in /dev_hdd0/autoexec.bat. The plugin lives inside vsh
 * and can reach this file itself, so it appends itself there.
 *
 * Three rules, from which everything else follows:
 *
 * 1. **Register only after confirmed operation**: after the first
 *    200 response from the server. By then it is proven that the plugin came up,
 *    the token is right and the network is there. Registering earlier risks
 *    that on every console boot a useless (or, at worst, XMB-crashing)
 *    module would start.
 *
 * 2. **Do not touch what is not ours.** The file usually already holds other plugins; our
 *    line is appended to them at the end, not instead of them. If our own line is already
 *    there, do nothing, however many times we restart.
 *
 * 3. **If we do not understand, we do not touch.** A file larger than the buffer is not rewritten
 *    at all: better not to register and leave it to the person than to cut off
 *    someone else's autostart at the buffer boundary.
 *
 * Line breaks are CRLF: that is how a working file looks on the console.
 * The write goes through a temporary file with a rename, as in queue.h:
 * an interrupted write of autoexec.bat would cost the person the whole autostart.
 * If the rename still fails, the old file is already
 * deleted by then, so the new content (including other people's lines in full) is written
 * in place directly.
 *
 * Before 1.1.0 the plugin was called gwm.sprx. The new version rewrites its line
 * to its own name in the same place, and a disabled one (behind a #) too, so that
 * it stays disabled. This is part of the move (migrate.h) and goes away
 * with it.
 *
 * Building the new content is separate from file operations and is covered by a
 * host test (tests/autostart_test.c).
 */

#ifndef GOWITHME_AUTOSTART_H
#define GOWITHME_AUTOSTART_H

#include <stdint.h>
#include <stddef.h>

#include "str.h"
#include "json.h"   /* gowithme_lit */

#define GOWITHME_AUTOEXEC_FILE "/dev_hdd0/autoexec.bat"
#define GOWITHME_AUTOEXEC_TMP  "/dev_hdd0/autoexec.tmp"

#define GOWITHME_PLUGIN_PATH   "/dev_hdd0/plugins/gowithme.club.sprx"
#define GOWITHME_LEGACY_PLUGIN_PATH "/dev_hdd0/plugins/gwm.sprx"
#define GOWITHME_LOAD_LINE     "/loadprx.ps3?prx=" GOWITHME_PLUGIN_PATH

/* How much we are ready to read and rewrite. Real files are hundreds of bytes. */
#define GOWITHME_AUTOEXEC_MAX  2048

/* Whether the substring is present. We have no strstr of our own: libc is not linked into the plugin. */
static int gowithme_has_substr(const char *hay, size_t hay_len, const char *needle)
{
	size_t n = gowithme_strlen(needle);

	if(n > hay_len) return 0;

	for(size_t i = 0; i + n <= hay_len; i++)
		if(gowithme_strncmp(hay + i, needle, n) == 0) return 1;

	return 0;
}

/* Lines with the old name: the first gets the new name in its place,
 * the rest (and all of them, if the new line is already there) are dropped. Other people's lines
 * are copied as they were. Returns the length or 0 if it does not fit. */
static size_t gowithme_autostart_rename(char *out, size_t out_size,
                                   const char *existing, size_t existing_len)
{
	const size_t old_len = gowithme_strlen(GOWITHME_LEGACY_PLUGIN_PATH);
	const size_t new_len = gowithme_strlen(GOWITHME_PLUGIN_PATH);
	int have_new = gowithme_has_substr(existing, existing_len, GOWITHME_PLUGIN_PATH);
	char *p = out;
	const char *end = out + out_size;
	size_t i = 0;

	while(i < existing_len)
	{
		size_t start = i;
		while(i < existing_len && existing[i] != '\n') i++;
		if(i < existing_len) i++;          /* the line break is part of the line */

		const char *line = existing + start;
		size_t len = i - start;

		if(!gowithme_has_substr(line, len, GOWITHME_LEGACY_PLUGIN_PATH))
		{
			if((size_t)(end - p) <= len) return 0;
			for(size_t k = 0; k < len; k++) *p++ = line[k];
			continue;
		}

		if(have_new) continue;
		have_new = 1;

		if((size_t)(end - p) <= len + new_len) return 0;
		for(size_t k = 0; k < len; )
		{
			if(k + old_len <= len && gowithme_strncmp(line + k, GOWITHME_LEGACY_PLUGIN_PATH, old_len) == 0)
			{
				p = gowithme_lit(p, end, GOWITHME_PLUGIN_PATH);
				k += old_len;
			}
			else *p++ = line[k++];
		}
	}

	return (size_t)(p - out);
}

/* Builds the new content of autoexec.bat. Returns its length or 0 if
 * there is nothing to do (the line is already there) or it cannot be done (does not fit).
 * A line with the old name is rewritten to the new one (gowithme_autostart_rename).
 *
 * existing may be empty: that is the "no file" case. Then we write the full
 * block with the XMB wait. If the file exists but has no wait in it, we also
 * write the whole block: without "wait xmb" the command may run before the XMB
 * is ready, and loading the plugin early crashes the console.
 */
static size_t gowithme_autostart_build(char *out, size_t out_size,
                                  const char *existing, size_t existing_len)
{
	static const char head[] = "wait xmb\r\nwait 5\r\n";
	static const char gap[]  = "wait 3\r\n";
	static const char line[] = GOWITHME_LOAD_LINE "\r\n";

	char *p = out;
	const char *end = out + out_size;

	if(gowithme_has_substr(existing, existing_len, GOWITHME_LEGACY_PLUGIN_PATH))
		return gowithme_autostart_rename(out, out_size, existing, existing_len);

	if(gowithme_has_substr(existing, existing_len, GOWITHME_PLUGIN_PATH)) return 0;

	/* Count ahead of time: a truncated autoexec.bat is worse than an unregistered one. */
	size_t need = existing_len + gowithme_strlen(line) + 2;
	need += gowithme_has_substr(existing, existing_len, "wait xmb") ? gowithme_strlen(gap)
	                                                           : gowithme_strlen(head);
	if(need >= out_size) return 0;

	for(size_t i = 0; i < existing_len; i++) *p++ = existing[i];

	if(existing_len)
	{
		/* Append on a new line, whatever the other file ends with. */
		if(p[-1] != '\n') { *p++ = '\r'; *p++ = '\n'; }

		p = gowithme_lit(p, end, gowithme_has_substr(existing, existing_len, "wait xmb")
		                    ? gap : head);
	}
	else p = gowithme_lit(p, end, head);

	p = gowithme_lit(p, end, line);

	return (size_t)(p - out);
}

/* A line without its line break equals text. */
static int gowithme_line_is(const char *line, size_t len, const char *text)
{
	while(len && (line[len - 1] == '\n' || line[len - 1] == '\r')) len--;
	return len == gowithme_strlen(text) && gowithme_strncmp(line, text, len) == 0;
}

/* The inverse of gowithme_autostart_build: the file without our line and without the wait
 * it put right before it ("wait 3" or "wait xmb" with
 * "wait 5"). Other people's lines are copied as they were. Lines only drop out,
 * so out is no smaller than existing. Returns the length. Needed only by the installer. */
static __attribute__((unused)) size_t gowithme_autostart_strip(char *out, const char *existing, size_t existing_len)
{
	size_t n = 0, i = 0;
	long last = -1, before = -1;       /* starts of the last two lines in out */

	while(i < existing_len)
	{
		size_t start = i;
		while(i < existing_len && existing[i] != '\n') i++;
		if(i < existing_len) i++;

		const char *line = existing + start;
		size_t len = i - start;

		if(gowithme_has_substr(line, len, GOWITHME_PLUGIN_PATH))
		{
			if(last >= 0 && gowithme_line_is(out + last, n - last, "wait 3")) n = last;
			else if(before >= 0 && gowithme_line_is(out + last, n - last, "wait 5") &&
			        gowithme_line_is(out + before, last - before, "wait xmb")) n = before;
			last = before = -1;
			continue;
		}

		before = last;
		last = (long)n;
		for(size_t k = 0; k < len; k++) out[n++] = line[k];
	}

	return n;
}

#ifndef GOWITHME_HOST_TEST

#include <cell/cell_fs.h>

static char gowithme_autoexec_buf[GOWITHME_AUTOEXEC_MAX];
static char gowithme_autoexec_new[GOWITHME_AUTOEXEC_MAX];

/* Returns 1 if the line was appended just now. */
static int gowithme_autostart_ensure(void)
{
	int fd;
	uint64_t got = 0, put = 0;

	if(cellFsOpen(GOWITHME_AUTOEXEC_FILE, CELL_FS_O_RDONLY, &fd, NULL, 0) == CELL_FS_SUCCEEDED)
	{
		if(cellFsRead(fd, gowithme_autoexec_buf, sizeof(gowithme_autoexec_buf), &got)
		   != CELL_FS_SUCCEEDED) got = 0;

		cellFsClose(fd);

		/* The file did not fit whole: it must not be rewritten. */
		if(got >= sizeof(gowithme_autoexec_buf)) return 0;
	}

	size_t len = gowithme_autostart_build(gowithme_autoexec_new, sizeof(gowithme_autoexec_new),
	                                 gowithme_autoexec_buf, (size_t)got);
	if(!len) return 0;

	if(cellFsOpen(GOWITHME_AUTOEXEC_TMP,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	int ret = cellFsWrite(fd, gowithme_autoexec_new, len, &put);
	cellFsClose(fd);

	/* Not everything was written: leave the autostart as it was. */
	if(ret != CELL_FS_SUCCEEDED || put != len)
	{
		cellFsUnlink(GOWITHME_AUTOEXEC_TMP);
		return 0;
	}

	cellFsUnlink(GOWITHME_AUTOEXEC_FILE);

	if(cellFsRename(GOWITHME_AUTOEXEC_TMP, GOWITHME_AUTOEXEC_FILE) == CELL_FS_SUCCEEDED)
		return 1;

	/* The rename failed and the old file is already gone. The new content
	 * includes other people's lines in full, so we put it in place
	 * directly: we must not leave the person without autoexec.bat. */
	if(cellFsOpen(GOWITHME_AUTOEXEC_FILE,
	              CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC,
	              &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

	put = 0;
	ret = cellFsWrite(fd, gowithme_autoexec_new, len, &put);
	cellFsClose(fd);

	return (ret == CELL_FS_SUCCEEDED && put == len);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_AUTOSTART_H */
