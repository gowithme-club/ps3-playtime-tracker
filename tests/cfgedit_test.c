/* Host test of the installer's edits to gowithme.club.cfg (installer/app/cfgedit.h).
 *
 * The file holds the console's link. An edit that drops a line it was not
 * asked to touch unlinks the console or sends the plugin to another server,
 * and nobody sees it until the next start.
 *
 *   make test-host
 */

#include <stdio.h>
#include <string.h>

#include "cfgedit.h"

static int failures = 0;

static void check(const char *what, const char *old, const char *key, const char *line, const char *want)
{
	char out[512];
	size_t n = cfg_edit(old, old ? strlen(old) : 0, key, line, out, sizeof(out));
	out[n] = 0;

	if(strcmp(out, want) == 0) { printf("  ok   %s\n", what); return; }
	printf("  FAIL %s: got «%s», expected «%s»\n", what, out, want);
	failures++;
}

int main(void)
{
	printf("config edits:\n");

	check("the first token", NULL, "token", "token = abc\r\n", "token = abc\r\n");
	check("a new token replaces the old one and goes first",
	      "host = 10.0.0.2\r\ntoken = old\r\nport = 8081\r\n", "token", "token = new\r\n",
	      "token = new\r\nhost = 10.0.0.2\r\nport = 8081\r\n");
	check("the token removed, the rest kept",
	      "token = old\r\npopups = false\r\n", "token", "", "popups = false\r\n");
	check("the only line removed: nothing is left", "token = old\r\n", "token", "", "");

	check("notifications off: right after the token",
	      "token = abc\r\nhost = 10.0.0.2\r\n", "popups", "popups = false\r\n",
	      "token = abc\r\npopups = false\r\nhost = 10.0.0.2\r\n");
	check("notifications back on: the old line is replaced, not doubled",
	      "token = abc\r\npopups = false\r\nhost = 10.0.0.2\r\n", "popups", "popups = true\r\n",
	      "token = abc\r\npopups = true\r\nhost = 10.0.0.2\r\n");
	check("a line set by hand further down is replaced too",
	      "token = abc\nhost = 10.0.0.2\n  popups=false\n", "popups", "popups = true\r\n",
	      "token = abc\npopups = true\r\nhost = 10.0.0.2\n");
	check("the token is the last line, with no line break",
	      "host = 10.0.0.2\r\ntoken = abc", "popups", "popups = false\r\n",
	      "host = 10.0.0.2\r\ntoken = abc\r\npopups = false\r\n");
	check("no token line: the setting goes first",
	      "host = 10.0.0.2\r\n", "popups", "popups = false\r\n", "popups = false\r\nhost = 10.0.0.2\r\n");

	check("a comment that mentions the key is not its line",
	      "token = abc\r\n# popups = false turns the notifications off\r\n", "popups", "popups = false\r\n",
	      "token = abc\r\npopups = false\r\n# popups = false turns the notifications off\r\n");
	check("a longer key is another key",
	      "token = abc\r\npopups_x = 1\r\n", "popups", "popups = false\r\n",
	      "token = abc\r\npopups = false\r\npopups_x = 1\r\n");

	/* A whole file ends with a line break: a cut one is told by that. */
	check("a last line with no line break gets one",
	      "token = abc\r\nhost = 10.0.0.2", "popups", "popups = true\r\n",
	      "token = abc\r\npopups = true\r\nhost = 10.0.0.2\r\n");

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("config edits: OK\n");
	return 0;
}
