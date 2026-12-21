/* What plugin/main.c takes from the SDK's sys/prx.h, for tests/loop_sim.c. */

#ifndef SIM_SYS_PRX_H
#define SIM_SYS_PRX_H

#include <stdint.h>

typedef int32_t sys_prx_id_t;

#define SYS_PRX_RESIDENT 0
#define SYS_PRX_STOP_OK  0

#define SYS_MODULE_INFO(name, attr, major, minor) extern int sim_module_info
#define SYS_MODULE_START(entry)                   extern int sim_module_start
#define SYS_MODULE_STOP(entry)                    extern int sim_module_stop

#endif
