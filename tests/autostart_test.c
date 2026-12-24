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

#define OURS   "/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\r\n"
#define OTHER  "/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx\r\n"
#define WAIT   "wait xmb\r\nwait 20\r\nwait xmb\r\n"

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

/* Nothing to write: the file is as it should be. */
static void leave_alone(const char *what, const char *existing)
{
	static char buf[GOWITHME_AUTOEXEC_MAX];
	const size_t n = gowithme_autostart_build(buf, sizeof(buf), existing, strlen(existing));

	if(!n) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    rewritten to: «%.*s»\n", what, (int)n, buf);
	failures++;
}

int main(void)
{
	char buf[GOWITHME_AUTOEXEC_MAX];

	printf("no file:\n");

	check("write our line with the wait before it",
	      build(buf, sizeof(buf), ""), WAIT OURS);

	printf("file with other plugins:\n");

	check("append at the end, others stay in place",
	      build(buf, sizeof(buf), "wait xmb\r\nwait 5\r\n" OTHER),
	      "wait xmb\r\nwait 5\r\n" OTHER WAIT OURS);

	check("no final newline: add our own",
	      build(buf, sizeof(buf), "wait xmb\r\n/loadprx.ps3?prx=/dev_hdd0/plugins/playtime_mk.sprx"),
	      "wait xmb\r\n" OTHER WAIT OURS);

	/* Without the XMB wait the command may run before the system is ready,
	 * and loading a plugin too early crashes the console. */
	check("no wait xmb in a foreign file: ours has its own",
	      build(buf, sizeof(buf), OTHER), OTHER WAIT OURS);

	printf("line already present:\n");

	leave_alone("not appended a second time", WAIT OURS);

	/* A commented-out line counts too: the person turned it off
	 * on purpose, and it must not be brought back without asking. */
	leave_alone("a disabled line is not resurrected", "# " OURS);
	leave_alone("a disabled line keeps its old wait", "wait xmb\r\nwait 5\r\n# " OURS);

	/* A wait we never wrote is the person's own. */
	leave_alone("a wait set by hand stays", "wait xmb\r\nwait 10\r\n" OURS);
	leave_alone("a line with no wait before it stays", OURS);

	printf("the wait of an earlier version:\n");

	check("our own file gets the present one",
	      build(buf, sizeof(buf), "wait xmb\r\nwait 5\r\n" OURS), WAIT OURS);

	check("after another plugin too, and that one stays as it was",
	      build(buf, sizeof(buf), "wait xmb\r\nwait 5\r\n" OTHER "wait 3\r\n" OURS),
	      "wait xmb\r\nwait 5\r\n" OTHER WAIT OURS);

	check("a plugin after ours keeps its place",
	      build(buf, sizeof(buf), "wait xmb\r\nwait 5\r\n" OURS "wait 3\r\n" OTHER),
	      WAIT OURS "wait 3\r\n" OTHER);

	check("line breaks an editor has changed are no obstacle",
	      build(buf, sizeof(buf), "wait xmb\nwait 5\n/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\n"),
	      WAIT "/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx\n");

	{
		static char once[GOWITHME_AUTOEXEC_MAX];

		strcpy(once, build(buf, sizeof(buf), "wait xmb\r\nwait 5\r\n" OURS));
		leave_alone("done once", once);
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

	check("our own file is empty", strip(buf, WAIT OURS), "");
	check("an earlier version's file too", strip(buf, "wait xmb\r\nwait 5\r\n" OURS), "");
	check("and its line after another plugin",
	      strip(buf, "wait xmb\r\nwait 5\r\n" OTHER "wait 3\r\n" OURS),
	      "wait xmb\r\nwait 5\r\n" OTHER);

	check("a foreign wait before our line stays", strip(buf, "wait 4\r\n" OURS), "wait 4\r\n");

	/* A plugin added after ours counts on our wait for the XMB. */
	check("what comes after our line keeps the wait",
	      strip(buf, WAIT OURS "wait 3\r\n" OTHER), WAIT "wait 3\r\n" OTHER);
	check("unless it waits for the XMB itself",
	      strip(buf, WAIT OURS "wait xmb\r\n" OTHER), "wait xmb\r\n" OTHER);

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
