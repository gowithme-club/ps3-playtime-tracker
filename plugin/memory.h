/* What is left of vsh's memory.
 *
 * vsh and its plugins share one pool of 18 MB. About a megabyte and a half of it
 * is free on the XMB, less with every plugin loaded, and a starting game takes most
 * of that for some seconds: the system loads modules of its own for it. When the
 * pool runs out at that moment the whole console stops, down to the network, until
 * the power button is held.
 *
 * So the plugin holds as little as it can. A module is counted in whole 64 KB
 * pages, one for the code and one for the data, whatever is in them; a thread's
 * stack is counted as it is, and that is what the plugin gives back between its
 * cycles (main.c). And when little is left, it takes nothing at all.
 */

#ifndef GOWITHME_MEMORY_H
#define GOWITHME_MEMORY_H

#include <sys/memory.h>
#include <stdint.h>

/* With less than this free the plugin sits a cycle out: its work takes 48 KB, and
 * the rest is for vsh to go on with meanwhile. A console with so little left for
 * good could not start a game anyway. */
#define GOWITHME_MEMORY_SPARE (128 * 1024)

/* Free bytes when last asked, for the status file (status.h). */
static uint32_t gowithme_memory_left = 0;

/* Whether there is room to work. A system that does not answer does not stop the plugin. */
static int gowithme_memory_enough(void)
{
	sys_memory_info_t info;

	if(sys_memory_get_user_memory_size(&info) != 0) return 1;

	gowithme_memory_left = (uint32_t)info.available_user_memory;
	return gowithme_memory_left >= GOWITHME_MEMORY_SPARE;
}

#endif /* GOWITHME_MEMORY_H */
