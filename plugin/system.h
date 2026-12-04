/* Что стоит на консоли: прошивка и пейлоад, для поля system в heartbeat.
 *
 * Сайт показывает это в скобках у консоли — «(4.92, PS3HEN 3.5.0)», как у
 * Switch и PS5, — и по этой строке поддержка читает отчёт. Читаем ровно так,
 * как vsh_menu из webMAN MOD, на чьём каркасе стоит плагин
 * (_Projects_/vsh_menu/include/sys_info.h):
 *
 * - прошивка — системный вызов 387 (platform info): первое слово, записанное
 *   шестнадцатерично («4092000»), даёт «4.92» по первой, третьей и четвёртой
 *   цифрам;
 * - пейлоад — системный вызов 8 Cobra: 0x7000 говорит, есть ли он вообще,
 *   0x1337 отвечает 0x1337 у PS3HEN, 0x7FFF отвечает 0x666 у Mamba; версия —
 *   0x1339 у HEN, 0x7001 у Cobra и Mamba. У HEN это три тетрады, 0x0MmP
 *   (HEN_REV в его исходниках: 0x0311 — 3.1.1, 0x0360 — 3.6.0), и пишем мы
 *   её так, как HEN называет свои релизы, а не как vsh_menu («3.11»).
 *
 * Чего не прочитали, того не шлём: пустое поле сервер просто не показывает.
 * Названия сборок CFW (Evilnat, Rebug) отсюда не видны, их и не угадываем.
 *
 * Форматирование отделено от системных вызовов и проверяется хостовым тестом
 * (tests/system_test.c).
 */

#ifndef GOWITHME_SYSTEM_H
#define GOWITHME_SYSTEM_H

#include <stdint.h>
#include <stddef.h>

static char gowithme_hex_digit(unsigned v)
{
	v &= 0xF;
	return (char)(v < 10 ? '0' + v : 'A' + (v - 10));
}

/* Число шестнадцатерично, без ведущих нулей, как "%X". */
static size_t gowithme_hex(char *out, size_t out_size, uint32_t v)
{
	char tmp[8];
	size_t n = 0, i;

	do { tmp[n++] = gowithme_hex_digit(v); v >>= 4; } while(v && n < sizeof(tmp));
	if(n >= out_size) return 0;
	for(i = 0; i < n; i++) out[i] = tmp[n - 1 - i];
	out[n] = 0;
	return n;
}

/* «4.92» из слова platform info; пустая строка, если оно не похоже на версию. */
static void gowithme_firmware_text(char *out, size_t out_size, uint32_t firmware_version)
{
	char hex[9];

	if(out_size) out[0] = 0;
	if(out_size < 5 || gowithme_hex(hex, sizeof(hex), firmware_version) < 4) return;

	out[0] = hex[0];
	out[1] = '.';
	out[2] = hex[2];
	out[3] = hex[3];
	out[4] = 0;
}

/* Дописывает число шестнадцатерично и, если просили, точку перед ним. */
static char *gowithme_hex_part(char *p, const char *end, int dot, uint32_t v)
{
	char num[9];

	if(dot && p < end - 1) *p++ = '.';
	if(gowithme_hex(num, sizeof(num), v))
		for(const char *q = num; *q && p < end - 1; q++) *p++ = *q;

	*p = 0;
	return p;
}

/* «PS3HEN 3.5.0», «Cobra 8.4», «Mamba 8.4». У HEN три тетрады — три числа.
 * У Cobra и Mamba — как у vsh_menu: младшая тетрада вместо байта, если в
 * ней ноль. */
static void gowithme_payload_text(char *out, size_t out_size, int hen, int mamba, uint16_t version)
{
	const char *name = hen ? "PS3HEN" : mamba ? "Mamba" : "Cobra";
	char *p = out;
	const char *end = out + out_size;

	if(!out_size) return;
	out[0] = 0;

	while(*name && p < end - 1) *p++ = *name++;
	if(p < end - 1) *p++ = ' ';

	p = gowithme_hex_part(p, end, 0, (uint32_t)(version >> 8));

	if(hen)
	{
		p = gowithme_hex_part(p, end, 1, (uint32_t)((version >> 4) & 0xF));
		gowithme_hex_part(p, end, 1, (uint32_t)(version & 0xF));
	}
	else gowithme_hex_part(p, end, 1, (version & 0xF) ? (uint32_t)(version & 0xFF)
	                                                  : (uint32_t)((version >> 4) & 0xF));
}

#ifndef GOWITHME_HOST_TEST

#include <sys/syscall.h>

static char gowithme_sys_firmware[8];
static char gowithme_sys_cfw[24];

/* Один раз на старте: прошивка и пейлоад за время работы не меняются. */
static void gowithme_system_read(void)
{
	/* Сколько слов пишет ядро, точно не известно — берём с запасом.
	 * Статический массив: инициализатор на стеке обернулся бы вызовом
	 * memset, а libc в плагин не линкуется. Вызов один, на старте. */
	static uint32_t info[16];
	{
		system_call_1(387, (uint64_t)(uint32_t)info);
		if((int32_t)p1 == 0)
			gowithme_firmware_text(gowithme_sys_firmware, sizeof(gowithme_sys_firmware), info[0]);
	}

	uint32_t probe = 0x99999999;
	{ system_call_2(8, 0x7000, (uint64_t)(uint32_t)&probe); }
	if(probe == 0x99999999) return;   /* пейлоада нет — не о чем говорить */

	int hen, mamba;
	{ system_call_1(8, 0x1337); hen = ((int)p1 == 0x1337); }
	{ system_call_1(8, 0x7FFF); mamba = ((int)p1 == 0x666); }

	uint16_t version = 0;
	if(hen) { system_call_1(8, 0x1339); version = (uint16_t)(int)p1; }
	else    { system_call_2(8, 0x7001, (uint64_t)(uint32_t)&version); }

	gowithme_payload_text(gowithme_sys_cfw, sizeof(gowithme_sys_cfw), hen, mamba, version);
}

#endif /* GOWITHME_HOST_TEST */

#endif /* GOWITHME_SYSTEM_H */
