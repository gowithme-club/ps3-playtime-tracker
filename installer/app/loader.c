#include <stdint.h>
#include <string.h>

#include <sys/syscall.h>

#include "autostart.h"   /* paths of the plugin, new and old */

#include "loader.h"

#define PLUGIN_NAME "gowithme.club.sprx"

#define SLOTS 7

#define OPCODE_PS3MAPI         0x7777
#define PS3MAPI_PLUGIN_INFO    0x0047
#define OPCODE_LOAD_PLUGIN     0x1EE7
#define OPCODE_UNLOAD_PLUGIN   0x364F

#define ERROR_NOENT     ((int)0x80010006)
#define ERROR_KRESOURCE ((int)0x80010011)

/* The kernel copies the name without a trailing zero, so buffers are zeroed before
  * each query. The sizes are the ones the payload expects. */
static char slot_name[32];
static char slot_file[256];

/* 0: the slot is taken and slot_file says by what, ERROR_NOENT: free, otherwise
  * the payload does not answer. */
static int slot_info(int slot)
{
	memset(slot_name, 0, sizeof(slot_name));
	memset(slot_file, 0, sizeof(slot_file));
	system_call_5(8, OPCODE_PS3MAPI, PS3MAPI_PLUGIN_INFO, (uint64_t)slot,
	              (uint64_t)(uint32_t)slot_name, (uint64_t)(uint32_t)slot_file);
	slot_file[sizeof(slot_file) - 1] = 0;
	return (int)(int32_t)p1;
}

int loader_available(void)
{
	int code = slot_info(1);
	return code == 0 || code == ERROR_NOENT;
}

static int slot_of(const char *file)
{
	for(int slot = 0; slot < SLOTS; slot++)
		if(slot_info(slot) == 0 && strstr(slot_file, file)) return slot;
	return -1;
}

int plugin_slot(void)
{
	return slot_of(PLUGIN_NAME);
}

static int unload(int slot)
{
	system_call_2(8, OPCODE_UNLOAD_PLUGIN, (uint64_t)slot);
	return (int)(int32_t)p1;
}

/* A free slot is taken from the first: webMAN does not see slot zero, and its
  * unload-by-name commands would find the plugin only in slots 1–6. */
int plugin_start(void)
{
	if(plugin_slot() >= 0) return 0;

	int code = ERROR_KRESOURCE;
	for(int slot = 1; slot < SLOTS; slot++)
	{
		if(slot_info(slot) != ERROR_NOENT) continue;

		{
			system_call_5(8, OPCODE_LOAD_PLUGIN, (uint64_t)slot, (uint64_t)(uint32_t)GOWITHME_PLUGIN_PATH, 0, 0);
			code = (int)(int32_t)p1;
		}
		if(code == ERROR_KRESOURCE) continue;
		break;
	}

	if(code == 0 && plugin_slot() < 0) code = -1;
	return code;
}

int plugin_stop(void)
{
	int slot = plugin_slot();
	if(slot < 0) return 0;

	int code = unload(slot);
	if(code == 0 && plugin_slot() >= 0) code = -1;
	return code;
}

int legacy_stop(void)
{
	int slot = slot_of(GOWITHME_LEGACY_PLUGIN_PATH);
	if(slot < 0) return 0;

	int code = unload(slot);
	if(code == 0 && slot_of(GOWITHME_LEGACY_PLUGIN_PATH) >= 0) code = -1;
	return code;
}
