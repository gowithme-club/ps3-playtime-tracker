/* Move from the names used before 1.1.0.
 *
 * Before 1.1.0 the plugin was called gwm.sprx, the config gwm.cfg, the working folder
 * /dev_hdd0/tmp/gwm. The new version takes the old ones over at startup, before the first
 * read: the config with the token by renaming, the folder with the unsent
 * queue and the open-session snapshot by renaming it whole or, if
 * the directory did not rename, file by file. The autostart line is rewritten by
 * autostart.h after the first 200 response.
 *
 * We do not touch gwm.sprx itself: the person deletes it (README, "Updating").
 *
 * Next to a running old plugin the new one does not start at all
 * (gowithme_legacy_loaded): both would track every session, and the server tells
 * sessions apart by exact start time, which differs between the two plugins by
 * seconds, and an hour of play would become two. A move while the old plugin is alive
 * would also pull the config and queue out from under it.
 *
 * Temporary code: remove together with GOWITHME_LEGACY_PLUGIN_PATH in autostart.h when
 * no PS3 with a version below 1.1.0 is left on the server.
 */

#ifndef GOWITHME_MIGRATE_H
#define GOWITHME_MIGRATE_H

#include <cell/cell_fs.h>
#include <sys/syscall.h>

#include "config.h"
#include "queue.h"

/* Module name in SYS_MODULE_INFO for versions before 1.1.0. */
#define GOWITHME_LEGACY_MODULE "gwm_stats"

/* Whether a plugin from before 1.1.0 is loaded in vsh. Syscall 496 is
 * _sys_prx_get_module_id_by_name: the module id is positive, an error is negative.
 * Any other answer is read as "no" and we work as usual. */
static int gowithme_legacy_loaded(void)
{
	system_call_3(496, (uint64_t)(uint32_t)GOWITHME_LEGACY_MODULE, 0, 0);
	return (int32_t)p1 > 0;
}

#define GOWITHME_LEGACY_CONFIG_FILE "/dev_hdd0/plugins/gwm.cfg"
#define GOWITHME_LEGACY_DIR         "/dev_hdd0/tmp/gwm"

static void gowithme_migrate_legacy(void)
{
	CellFsStat st;

	if(cellFsStat(GOWITHME_CONFIG_FILE, &st) != CELL_FS_SUCCEEDED
	   && cellFsStat(GOWITHME_LEGACY_CONFIG_FILE, &st) == CELL_FS_SUCCEEDED)
		cellFsRename(GOWITHME_LEGACY_CONFIG_FILE, GOWITHME_CONFIG_FILE);

	/* The new folder already exists, so the move happened, and the old folder, if
	 * it appeared again, belongs to a gwm.sprx running alongside. */
	if(cellFsStat(GOWITHME_QUEUE_DIR, &st) == CELL_FS_SUCCEEDED) return;
	if(cellFsStat(GOWITHME_LEGACY_DIR, &st) != CELL_FS_SUCCEEDED) return;

	if(cellFsRename(GOWITHME_LEGACY_DIR, GOWITHME_QUEUE_DIR) == CELL_FS_SUCCEEDED) return;

	/* What must not be lost: the unsent and the session cut off
	 * by switching off. Status the plugin rewrites itself on the very first cycle. */
	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777);
	cellFsRename(GOWITHME_LEGACY_DIR "/queue.jsonl", GOWITHME_QUEUE_DIR "/queue.jsonl");
	cellFsRename(GOWITHME_LEGACY_DIR "/open.jsonl", GOWITHME_QUEUE_DIR "/open.jsonl");
}

#endif /* GOWITHME_MIGRATE_H */
