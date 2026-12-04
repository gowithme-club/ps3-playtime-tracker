/* Host test of the self-registration in the autostart.
 *
 * The plugin rewrites /dev_hdd0/autoexec.bat, a file it does not own:
 * other plugins live there, and a mistake costs the person their whole
 * autostart. So building the new contents is checked here, not on the
 * console.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "autostart.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:      «%s»\n    expected: «%s»\n", what, got, want);
	failures++;
}

static const char *build(char *out, size_t size, const char *existing)
{
	size_t n = gowithme_autostart_build(out, size, existing, strlen(existing));

	out[n] = 0;
	return out;
}

static const char *strip(char *out, const char *existing)
{
	out[gowithme_autostart_strip(out, existing, strlen(existing))] = 0;
	return out;
}

int main(void)
{
	char buf[GOWITHME_AUTOEXEC_MAX];

	printf("no file:\n");

	check("write the full block with the XMB wait",
	      build(buf, sizeof(buf), ""),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	printf("file with other plugins:\n");

	check("append at the end, others stay in place",
	      build(buf, sizeof(buf),
	            "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("no final newline: add our own",
	      build(buf, sizeof(buf),
	            "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx"),
	      "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	/* Without the XMB wait the command may run before the system is ready,
	 * and loading a plugin too early crashes the console. */
	check("no wait xmb in a foreign file: add our own wait",
	      build(buf, sizeof(buf), "/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	printf("line already present:\n");

	{
		const char *same =
			"wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n";

		if(gowithme_autostart_build(buf, sizeof(buf), same, strlen(same)) == 0)
			printf("  ok   not appended a second time\n");
		else { printf("  FAIL duplicated the line\n"); failures++; }
	}

	{
		/* A commented-out line counts too: the person turned it off
		 * on purpose, and it must not be brought back without asking. */
		const char *off = "# /loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n";

		if(gowithme_autostart_build(buf, sizeof(buf), off, strlen(off)) == 0)
			printf("  ok   a disabled line is not resurrected\n");
		else { printf("  FAIL rewrote a disabled line\n"); failures++; }
	}

	printf("migration from gwm.sprx:\n");

	check("the old line gets the new name in place",
	      build(buf, sizeof(buf),
	            "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"
	            "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"),
	      "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"
	      "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n");

	check("a disabled old line stays disabled",
	      build(buf, sizeof(buf), "# /loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"),
	      "# /loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("the new line is already there: the old one drops out",
	      build(buf, sizeof(buf),
	            "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx\r\n"
	            "wait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "wait xmb\r\nwait 3\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n");

	check("last line without a newline",
	      build(buf, sizeof(buf), "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gwm.sprx"),
	      "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx");

	printf("removal:\n");

	{
		/* Removal returns the file exactly to what it was before us. */
		const char *before[] = {
			"wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n",
			"/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n",
			"wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx",
			"wait 3\r\nwait xmb\r\n/mount_ps3/dev_hdd0/PS3ISO/Some.iso\r\n",
		};
		char after[GOWITHME_AUTOEXEC_MAX];

		for(size_t k = 0; k < sizeof(before) / sizeof(before[0]); k++)
		{
			strip(after, build(buf, sizeof(buf), before[k]));

			/* Without a final newline we added our own: it stays. */
			char want[256];
			snprintf(want, sizeof(want), "%s%s", before[k],
			         before[k][strlen(before[k]) - 1] == '\n' ? "" : "\r\n");
			check("added and removed: file as it was", after, want);
		}
	}

	check("our own file is empty",
	      strip(buf, "wait xmb\r\nwait 5\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "");

	check("a foreign wait before our line stays",
	      strip(buf, "wait 4\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"),
	      "wait 4\r\n");

	printf("limits:\n");

	{
		/* If it does not fit, do not touch it at all: a truncated autoexec.bat means
		 * losing someone else's autostart. */
		char big[GOWITHME_AUTOEXEC_MAX];
		size_t fill = sizeof(big) - 40;

		memset(big, 'x', fill);
		big[fill] = 0;

		if(gowithme_autostart_build(buf, sizeof(buf), big, fill) == 0)
			printf("  ok   a file that is too big is not rewritten\n");
		else { printf("  FAIL truncated a foreign file\n"); failures++; }
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
