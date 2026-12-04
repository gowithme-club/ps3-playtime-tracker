/* Хостовый тест строки «что стоит на консоли» для heartbeat.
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

	printf("  FAIL %s\n    получено:  «%s»\n    ожидалось: «%s»\n", what, got, want);
	failures++;
}

int main(void)
{
	char buf[24];

	printf("прошивка:\n");
	gowithme_firmware_text(buf, sizeof(buf), 0x04092000); check("4.92", buf, "4.92");
	gowithme_firmware_text(buf, sizeof(buf), 0x04090000); check("4.90", buf, "4.90");
	gowithme_firmware_text(buf, sizeof(buf), 0x04081000); check("4.81", buf, "4.81");
	gowithme_firmware_text(buf, sizeof(buf), 0);          check("ноль — пусто", buf, "");

	printf("пейлоад:\n");
	/* HEN_REV из исходников PS3HEN: 0x0MmP. */
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0350); check("PS3HEN 3.5.0", buf, "PS3HEN 3.5.0");
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0311); check("PS3HEN 3.1.1", buf, "PS3HEN 3.1.1");
	gowithme_payload_text(buf, sizeof(buf), 1, 0, 0x0360); check("PS3HEN 3.6.0", buf, "PS3HEN 3.6.0");
	gowithme_payload_text(buf, sizeof(buf), 0, 0, 0x0840); check("Cobra 8.4", buf, "Cobra 8.4");
	gowithme_payload_text(buf, sizeof(buf), 0, 1, 0x0850); check("Mamba 8.5", buf, "Mamba 8.5");

	{
		char tiny[8];
		gowithme_payload_text(tiny, sizeof(tiny), 1, 0, 0x0350);
		check("не вылезаем за буфер", tiny, "PS3HEN ");
	}

	if(failures) { printf("провалено: %d\n", failures); return 1; }
	printf("все проверки прошли\n");
	return 0;
}
