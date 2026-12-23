/* Host test of game detection.
 *
 * The check cycle on the PS3 itself is very expensive: build in an emulated VM,
 * sign, copy over FTP, reboot the console. So everything that can be
 * checked without the hardware is checked here, with plain clang on a Mac.
 *
 * vsh is replaced with stubs: a running God of War HD is imitated.
 *
 *   make test-host
 */

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Stubs instead of vsh: imitate game_plugin with God of War HD */
static char fake_info[0x114];
static int32_t fake_answer = 0;
static int32_t fake_gameInfo(void *out) { memcpy(out, fake_info, sizeof(fake_info)); return fake_answer; }
static void *fake_vtable[16];
static int  fake_mode = 1, fake_view = 42;
static int  fake_running_mode(void) { return fake_mode; }
static int  fake_names_process = 1;
static uint32_t fake_process(void) { return 0x1010200; }
static int  fake_view_find(const char *n) { return strcmp(n, "game_plugin") ? 0 : fake_view; }
static void *fake_get_iface(int v, int i) { (void)v; (void)i; return fake_vtable; }

static void *getNIDfunc(const char *mod, uint32_t nid)
{
    if (!strcmp(mod, "vshmain") && nid == 0xEB757101) return (void*)fake_running_mode;
    if (!strcmp(mod, "vshmain") && nid == 0x0624D3AE) return fake_names_process ? (void*)fake_process : NULL;
    if (!strcmp(mod, "paf") && nid == 0xF21655F3)     return (void*)fake_view_find;
    if (!strcmp(mod, "paf") && nid == 0x23AFB290)     return (void*)fake_get_iface;
    return NULL;
}

#include "game.h"

static int failures = 0;

/* The process comes with whatever runs, and never with the XMB. */
static void check(const char *what, int want)
{
    gowithme_game_t g;
    int got = gowithme_get_game(&g);
    uint32_t process = want == GOWITHME_ON_XMB || !fake_names_process ? 0 : 0x1010200;

    if (got == want && g.process == process) { printf("  ok   %s\n", what); return; }
    printf("  FAIL %s: got %d, expected %d, process %x\n", what, got, want, g.process);
    failures++;
}

int main(void)
{
    fake_vtable[GOWITHME_GAMEINFO_VTABLE_INDEX] = (void*)fake_gameInfo;
    strcpy(fake_info + GOWITHME_GAMEINFO_ID_OFF, "NPUA80490");
    strcpy(fake_info + GOWITHME_GAMEINFO_TT_OFF, "God of War HD");

    gowithme_game_t g;
    int r = gowithme_get_game(&g);
    printf("detected=%d title_id=%s title=%s\n", r, g.title_id, g.title);
    if (!(r == GOWITHME_IN_GAME && !strcmp(g.title_id, "NPUA80490") && !strcmp(g.title, "God of War HD"))) failures++;

    check("with its process", GOWITHME_IN_GAME);
    fake_names_process = 0;
    check("a vsh that does not give the process", GOWITHME_IN_GAME);
    fake_names_process = 1;

    /* Something runs, but vsh does not name it: a game still loading is not the XMB. */
    fake_view = 0;
    check("running, no game_plugin yet", GOWITHME_IN_UNKNOWN);
    fake_view = 42;
    fake_answer = -1;
    check("running, gameInfo refuses", GOWITHME_IN_UNKNOWN);
    fake_answer = 0;
    fake_info[GOWITHME_GAMEINFO_ID_OFF] = 0;
    check("running, no title id yet", GOWITHME_IN_UNKNOWN);

    strcpy(fake_info + GOWITHME_GAMEINFO_ID_OFF, GOWITHME_INSTALLER_TITLE_ID);
    check("our own installer counts as the XMB", GOWITHME_ON_XMB);

    /* game_plugin is there during a PKG installation too. */
    strcpy(fake_info + GOWITHME_GAMEINFO_ID_OFF, "NPUA80490");
    fake_mode = 0;
    check("the XMB, whatever game_plugin says", GOWITHME_ON_XMB);

    return failures != 0;
}
