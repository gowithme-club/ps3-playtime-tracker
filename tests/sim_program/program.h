/* The SDK as the installer sees it, for tests/installer_flow_test.c: no screen, no
 * pad, no file system. The headers beside this one only lead here. */

#ifndef SIM_PROGRAM_H
#define SIM_PROGRAM_H

#include <stdint.h>
#include <stdlib.h>

#define CELL_OK 0

/* ---------- the process, its time and system calls ---------- */

#define SYS_PROCESS_PARAM(priority, stack)
#define SYS_PROCESS_PRIMARY_STACK_SIZE_64K 0

static inline void sys_game_process_exitspawn2(const char *path, const char *const *argv, const char *const *envp,
                                               void *data, size_t size, int priority, uint64_t flags)
{
	(void)path; (void)argv; (void)envp; (void)data; (void)size; (void)priority; (void)flags;
}

int64_t sys_time_get_system_time(void);
static inline int sys_timer_usleep(unsigned us) { (void)us; return 0; }

#define system_call_1(n, a)    uint64_t p1 = 0x80010003u; (void)p1
#define system_call_2(n, a, b) uint64_t p1 = 0x80010003u; (void)p1

/* ---------- modules, files ---------- */

#define CELL_SYSMODULE_FS 0
#define CELL_SYSMODULE_IO 0
static inline int cellSysmoduleLoadModule(int module) { (void)module; return CELL_OK; }

#define CELL_FS_SUCCEEDED 0
#define CELL_FS_O_RDONLY  0
typedef struct { uint64_t st_size; } CellFsStat;
static inline int cellFsStat(const char *path, CellFsStat *st) { (void)path; st->st_size = 0; return -1; }
static inline int cellFsOpen(const char *path, int flags, int *fd, const void *arg, uint64_t size)
{
	(void)path; (void)flags; (void)arg; (void)size; *fd = -1; return -1;
}
static inline int cellFsRead(int fd, void *data, uint64_t size, uint64_t *got)
{
	(void)fd; (void)data; (void)size; *got = 0; return -1;
}
static inline int cellFsClose(int fd) { (void)fd; return CELL_OK; }

/* ---------- the screen ---------- */

typedef struct { void *localAddress; uint32_t localSize; } CellGcmConfig;
typedef struct { struct { int resolutionId; } displayMode; } CellVideoOutState;
typedef struct { uint16_t width, height; } CellVideoOutResolution;
typedef struct { int resolutionId, format; uint32_t pitch; } CellVideoOutConfiguration;

#define CELL_VIDEO_OUT_PRIMARY 0
#define CELL_VIDEO_OUT_BUFFER_COLOR_FORMAT_X8R8G8B8 0
#define CELL_GCM_DISPLAY_VSYNC 0
#define gCellGcmCurrentContext NULL

static inline void *memalign(size_t align, size_t size) { (void)align; return malloc(size); }
static inline int cellGcmInit(uint32_t commands, uint32_t size, void *host) { (void)commands; (void)size; (void)host; return -1; }
static inline int cellVideoOutGetState(int out, int device, CellVideoOutState *s) { (void)out; (void)device; (void)s; return -1; }
static inline int cellVideoOutGetResolution(int id, CellVideoOutResolution *r) { (void)id; (void)r; return -1; }
static inline int cellVideoOutConfigure(int out, CellVideoOutConfiguration *c, void *option, int wait)
{
	(void)out; (void)c; (void)option; (void)wait; return -1;
}
static inline void cellGcmSetFlipMode(int mode) { (void)mode; }
static inline void cellGcmGetConfiguration(CellGcmConfig *config) { config->localAddress = NULL; config->localSize = 0; }
static inline int cellGcmAddressToOffset(const void *address, uint32_t *offset) { (void)address; (void)offset; return -1; }
static inline int cellGcmSetDisplayBuffer(uint8_t id, uint32_t offset, uint32_t pitch, uint32_t width, uint32_t height)
{
	(void)id; (void)offset; (void)pitch; (void)width; (void)height; return -1;
}
static inline uint32_t cellGcmGetFlipStatus(void) { return 0; }
static inline void cellGcmResetFlipStatus(void) {}
static inline int cellGcmSetFlip(void *context, uint8_t id) { (void)context; (void)id; return CELL_OK; }
static inline void cellGcmFlush(void *context) { (void)context; }
static inline void cellGcmSetWaitFlip(void *context) { (void)context; }

/* ---------- the pad ---------- */

#define CELL_PAD_MAX_PORT_NUM        7
#define CELL_PAD_BTN_OFFSET_DIGITAL1 2
#define CELL_PAD_BTN_OFFSET_DIGITAL2 3
#define CELL_PAD_CTRL_UP       0x10
#define CELL_PAD_CTRL_RIGHT    0x20
#define CELL_PAD_CTRL_DOWN     0x40
#define CELL_PAD_CTRL_LEFT     0x80
#define CELL_PAD_CTRL_R1       0x08
#define CELL_PAD_CTRL_TRIANGLE 0x10
#define CELL_PAD_CTRL_CIRCLE   0x20
#define CELL_PAD_CTRL_CROSS    0x40
#define CELL_PAD_CTRL_SQUARE   0x80
typedef struct { int32_t len; uint16_t button[64]; } CellPadData;
static inline int cellPadInit(uint32_t ports) { (void)ports; return CELL_OK; }
static inline int cellPadEnd(void) { return CELL_OK; }
static inline int cellPadGetData(uint32_t port, CellPadData *data) { (void)port; data->len = 0; return CELL_OK; }

/* ---------- the console's settings ---------- */

#define CELL_SYSUTIL_REQUEST_EXITGAME 0x0101
#define CELL_SYSUTIL_SYSTEMPARAM_ID_LANG 0
#define CELL_SYSUTIL_SYSTEMPARAM_ID_ENTER_BUTTON_ASSIGN 1
#define CELL_SYSUTIL_SYSTEMPARAM_ID_NICKNAME 2
#define CELL_SYSUTIL_SYSTEMPARAM_NICKNAME_SIZE 128
#define CELL_SYSUTIL_ENTER_BUTTON_ASSIGN_CIRCLE 0
static inline int cellSysutilRegisterCallback(int slot, void (*f)(uint64_t, uint64_t, void *), void *arg)
{
	(void)slot; (void)f; (void)arg; return CELL_OK;
}
static inline int cellSysutilCheckCallback(void) { return CELL_OK; }
static inline int cellSysutilGetSystemParamInt(int id, int *value) { (void)id; (void)value; return -1; }
static inline int cellSysutilGetSystemParamString(int id, char *text, uint32_t size) { (void)id; (void)size; text[0] = 0; return CELL_OK; }

#endif
