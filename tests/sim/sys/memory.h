/* What plugin/memory.h takes from the SDK's sys/memory.h, for tests/loop_sim.c. */

#ifndef SIM_SYS_MEMORY_H
#define SIM_SYS_MEMORY_H

#include <stddef.h>

typedef struct
{
	size_t total_user_memory;
	size_t available_user_memory;
} sys_memory_info_t;

int sys_memory_get_user_memory_size(sys_memory_info_t *info);

#endif
