/* Host test of parsing gowithme.club.cfg.
 *
 * The config is edited by a person in a text editor, and a mistake in it shows only on
 * the console: the plugin would silently go to someone else's host or turn off
 * notifications that nobody asked to turn off. So the parsing is checked here.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "config.h"

static int failures = 0;

static void check_str(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: got «%s», expected «%s»\n", what, got, want);
	failures++;
}

static void check_int(const char *what, int got, int want)
{
	if(got == want) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s: got %d, expected %d\n", what, got, want);
	failures++;
}

/* Runs the config lines through the parser, the way gowithme_config_load does. */
static void parse(gowithme_config_t *c, const char *text)
{
	char buf[512];
	char *line = buf;

	gowithme_cfg_defaults(c);
	snprintf(buf, sizeof(buf), "%s", text);

	while(*line)
	{
		char *nl = line;
		while(*nl && *nl != '\n') nl++;

		int last = (*nl == 0);
		*nl = 0;
		gowithme_cfg_line(c, line);

		if(last) break;
		line = nl + 1;
	}
}

int main(void)
{
	gowithme_config_t c;

	printf("defaults:\n");

	gowithme_cfg_defaults(&c);
	check_str("host", c.host, "gowithme.club");
	check_int("port", c.port, 80);
	check_int("notifications on", c.popups, 1);
	check_int("self-registration on", c.autostart, 1);
	check_str("no token", c.token, "");

	printf("minimal user config:\n");

	parse(&c, "token = abc123\n");
	check_str("token read", c.token, "abc123");
	check_str("host stays the default", c.host, "gowithme.club");
	check_int("notifications stay on", c.popups, 1);
	check_int("self-registration stays on", c.autostart, 1);

	printf("popups:\n");

	parse(&c, "token = t\npopups = false\n");
	check_int("false turns off", c.popups, 0);

	parse(&c, "token = t\npopups = False\n");
	check_int("case does not matter", c.popups, 0);

	parse(&c, "token = t\npopups = 0\n");
	check_int("zero turns off too", c.popups, 0);

	parse(&c, "token = t\npopups = off\n");
	check_int("off turns off", c.popups, 0);

	parse(&c, "token = t\npopups = true\n");
	check_int("true turns on", c.popups, 1);

	/* A typo must not silently turn off what the person did not ask to turn off. */
	parse(&c, "token = t\npopups = fasle\n");
	check_int("a typo leaves it as it was", c.popups, 1);

	/* With this key the person opts out of the autostart, and with it prevents
	 * the line removed by hand after an XMB crash from coming back (TROUBLESHOOTING.md).
	 * An unparsed autostart would cost them another crash. */
	printf("autostart:\n");

	parse(&c, "token = t\nautostart = false\n");
	check_int("false turns off", c.autostart, 0);
	check_int("notifications are not touched", c.popups, 1);

	parse(&c, "token = t\nautostart = OFF\n");
	check_int("off in upper case too", c.autostart, 0);

	parse(&c, "token = t\nautostart = 0\n");
	check_int("zero turns off too", c.autostart, 0);

	parse(&c, "token = t\nautostart = true\n");
	check_int("true turns on", c.autostart, 1);

	parse(&c, "token = t\nautostart = nope\n");
	check_int("a typo leaves it as it was", c.autostart, 1);

	parse(&c, "token = t\npopups = false\n");
	check_int("popups does not turn off self-registration", c.autostart, 1);

	printf("misc:\n");

	parse(&c, "# comment\ntoken = \"t\"\n; another comment\nport = 8081\n");
	check_str("quotes are stripped", c.token, "t");
	check_int("port overridden", c.port, 8081);

	parse(&c, "token = t\nport = 99999\n");
	check_int("an impossible port is ignored", c.port, 80);

	parse(&c, "  token   =   t   \r\naccount = SamplePlayer\r\n");
	check_str("spaces and CRLF", c.token, "t");
	check_str("profile", c.account, "SamplePlayer");

	/* The file is re-read on every poll cycle; a working config changes only
	 * to a different token, except popups, which follows the file. */
	printf("config changed on the fly:\n");
	{
		gowithme_config_t held, fresh;

		parse(&held, "");
		parse(&fresh, "token = first\naccount = SamplePlayer\npopups = false\n");
		check_int("token appeared: adopted", gowithme_cfg_adopt(&held, &fresh), 1);
		check_str("token", held.token, "first");
		check_str("profile", held.account, "SamplePlayer");
		check_int("notifications", held.popups, 0);
		check_int("config with a token", held.valid, 1);

		parse(&fresh, "token = first\npopups = true\n");
		check_int("same token: not adopted", gowithme_cfg_adopt(&held, &fresh), 0);
		check_int("notifications follow the file", held.popups, 1);
		check_str("profile unchanged", held.account, "SamplePlayer");

		parse(&fresh, "token = first\npopups = false\n");
		gowithme_cfg_adopt(&held, &fresh);
		check_int("notifications off again", held.popups, 0);

		/* The file was erased or is being rewritten right now: read without a token. */
		parse(&fresh, "");
		check_int("empty file: nothing changes", gowithme_cfg_adopt(&held, &fresh), 0);
		check_str("token unchanged", held.token, "first");
		check_str("profile unchanged", held.account, "SamplePlayer");

		parse(&fresh, "token = second\nhost = 192.168.1.2\nport = 8081\nautostart = false\n");
		check_int("different token: adopted", gowithme_cfg_adopt(&held, &fresh), 1);
		check_str("new token", held.token, "second");
		check_str("profile from the new file, not the old one", held.account, "");
		check_str("host", held.host, "192.168.1.2");
		check_int("port", held.port, 8081);
		check_int("notifications from the new file", held.popups, 1);
		check_int("self-registration", held.autostart, 0);
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
