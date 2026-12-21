/* The console's system calls, for tests/loop_sim.c: the number goes to the
 * simulator, the arguments (console addresses) are not looked at. The result is
 * left in p1, as the SDK's macros leave it. */

#ifndef SIM_SYS_SYSCALL_H
#define SIM_SYS_SYSCALL_H

#if defined(__has_include_next)
#if __has_include_next(<sys/syscall.h>)
#include_next <sys/syscall.h>
#endif
#endif

#include <stdint.h>

uint64_t sim_syscall(int number);

#define system_call_1(n, a)       uint64_t p1 = sim_syscall(n); (void)p1
#define system_call_2(n, a, b)    uint64_t p1 = sim_syscall(n); (void)p1
#define system_call_3(n, a, b, c) uint64_t p1 = sim_syscall(n); (void)p1

#endif
