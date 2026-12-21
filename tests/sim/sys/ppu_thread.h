/* What plugin/main.c takes from the SDK's sys/ppu_thread.h, for tests/loop_sim.c.
 * The simulator runs the worker thread's function itself; these only link. */

#ifndef SIM_SYS_PPU_THREAD_H
#define SIM_SYS_PPU_THREAD_H

#include <stdint.h>

typedef uint64_t sys_ppu_thread_t;

int  sys_ppu_thread_create(sys_ppu_thread_t *id, void (*entry)(uint64_t), uint64_t arg,
                           int prio, uint32_t stack, uint64_t flags, const char *name);
int  sys_ppu_thread_join(sys_ppu_thread_t id, uint64_t *exit_code);
void sys_ppu_thread_exit(uint64_t exit_code);

#endif
