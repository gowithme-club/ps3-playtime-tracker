/* What the plugin takes from the SDK's cell/cell_fs.h, for tests/loop_sim.c:
 * the simulator keeps the console's disk in memory. */

#ifndef SIM_CELL_FS_H
#define SIM_CELL_FS_H

#include <stdint.h>
#include <stddef.h>

#define CELL_FS_SUCCEEDED 0

#define CELL_FS_O_RDONLY 0
#define CELL_FS_O_WRONLY 1
#define CELL_FS_O_CREAT  0100
#define CELL_FS_O_TRUNC  01000
#define CELL_FS_O_APPEND 02000

#define CELL_FS_SEEK_SET 0

typedef struct
{
	uint32_t st_mode;
	int64_t  st_atime;
	int64_t  st_mtime;
	int64_t  st_ctime;
	uint64_t st_size;
} CellFsStat;

typedef struct
{
	uint8_t d_type;
	uint8_t d_namlen;
	char    d_name[256];
} CellFsDirent;

int cellFsOpen(const char *path, int flags, int *fd, const void *arg, uint64_t size);
int cellFsRead(int fd, void *buf, uint64_t size, uint64_t *got);
int cellFsWrite(int fd, const void *buf, uint64_t size, uint64_t *put);
int cellFsLseek(int fd, int64_t offset, int whence, uint64_t *pos);
int cellFsClose(int fd);
int cellFsStat(const char *path, CellFsStat *st);
int cellFsUnlink(const char *path);
int cellFsRename(const char *from, const char *to);
int cellFsMkdir(const char *path, int mode);
int cellFsOpendir(const char *path, int *fd);
int cellFsReaddir(int fd, CellFsDirent *entry, uint64_t *got);
int cellFsClosedir(int fd);

#endif
