/* Host test of the "what is installed on the console" string for the heartbeat.
 *
 *   make test-host
 */

#define GOWITHME_HOST_TEST 1

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "system.h"

static int failures = 0;

static void check(const char *what, const char *got, const char *want)
{
	if(strcmp(got, want) == 0) { printf("  ok   %s\n", what); return; }

	printf("  FAIL %s\n    got:      «%s»\n    expected: «%s»\n", what, got, want);
	failures++;
}

int main(void)
{
	char buf[24];

	printf("console name:\n");
	{
		char name[8];

		gowithme_name_text(name, sizeof(name), "PS3-123");  check("fits whole", name, "PS3-123");
		gowithme_name_text(name, sizeof(name), "PS3-12345"); check("cut to size", name, "PS3-123");
		/* Seven bytes would end inside the fourth two-byte letter. */
		gowithme_name_text(name, sizeof(name), "Гостиная"); check("cut at a whole character", name, "Гос");
		gowithme_name_text(name, sizeof(name), "Гост");      check("a whole character at the edge stays", name, "Гос");
		gowithme_name_text(name, sizeof(name), "   ");       check("only spaces: empty", name, "");
		gowithme_name_text(name, sizeof(name), "");          check("empty", name, "");
	}

	printf("firmware:\n");
	gowithme_firmware_text(buf, sizeof(buf), 0x04092000); check("4.92", buf, "4.92");
	gowithme_firmware_text(buf, sizeof(buf), 0x04090000); check("4.90", buf, "4.90");
	gowithme_firmware_text(buf, sizeof(buf), 0x04081000); check("4.81", buf, "4.81");
	gowithme_firmware_text(buf, sizeof(buf), 0);          check("zero: empty", buf, "");

	printf("payload:\n");
	/* HEN_REV from the PS3HEN sources: 0x0MmP. */
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0350); check("PS3HEN 3.5.0", buf, "PS3HEN 3.5.0");
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0311); check("PS3HEN 3.1.1", buf, "PS3HEN 3.1.1");
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0360); check("PS3HEN 3.6.0", buf, "PS3HEN 3.6.0");
	gowithme_payload_text(buf, sizeof(buf), 0, 0, 0x0840); check("Cobra 8.4", buf, "Cobra 8.4");
	gowithme_payload_text(buf, sizeof(buf), 0, 1, 0x0850); check("Mamba 8.5", buf, "Mamba 8.5");

	{
		char tiny[8];
		gowithme_payload_text(tiny, sizeof(tiny), 1, 0, 0x0350);
		check("does not run past the buffer", tiny, "PS3HEN ");
	}

	if(failures) { printf("failed: %d\n", failures); return 1; }
	printf("all checks passed\n");
	return 0;
}
