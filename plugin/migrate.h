/* Переезд с имён до 1.1.0.
 *
 * До 1.1.0 плагин назывался gwm.sprx, конфиг — gwm.cfg, служебная папка —
 * /dev_hdd0/tmp/gwm. Новая версия забирает старое себе на старте, до первого
 * чтения: конфиг с токеном — переименованием, папку с неотправленной
 * очередью и снимком открытой сессии — переименованием целиком или, если
 * каталог не переименовался, по файлам. Строку автозагрузки переписывает
 * autostart.h после первого ответа 200.
 *
 * Сам gwm.sprx не трогаем: он может быть загружен прямо сейчас, а удаляет
 * его человек (README, «Обновление»).
 *
 * Временный код: убрать вместе с GWM_LEGACY_PLUGIN_PATH в autostart.h, когда
 * на сервере не останется PS3 с версией ниже 1.1.0.
 */

#ifndef GWM_MIGRATE_H
#define GWM_MIGRATE_H

#include <cell/cell_fs.h>

#include "config.h"
#include "queue.h"

#define GWM_LEGACY_CONFIG_FILE "/dev_hdd0/plugins/gwm.cfg"
#define GWM_LEGACY_DIR         "/dev_hdd0/tmp/gwm"

static void gwm_migrate_legacy(void)
{
	CellFsStat st;

	if(cellFsStat(GWM_CONFIG_FILE, &st) != CELL_FS_SUCCEEDED
	   && cellFsStat(GWM_LEGACY_CONFIG_FILE, &st) == CELL_FS_SUCCEEDED)
		cellFsRename(GWM_LEGACY_CONFIG_FILE, GWM_CONFIG_FILE);

	/* Новая папка уже есть — значит, переезд был, а старая папка, если
	 * она снова появилась, принадлежит работающему рядом gwm.sprx. */
	if(cellFsStat(GWM_QUEUE_DIR, &st) == CELL_FS_SUCCEEDED) return;
	if(cellFsStat(GWM_LEGACY_DIR, &st) != CELL_FS_SUCCEEDED) return;

	if(cellFsRename(GWM_LEGACY_DIR, GWM_QUEUE_DIR) == CELL_FS_SUCCEEDED) return;

	/* То, что нельзя потерять: неотправленное и сессию, оборванную
	 * выключением. Статус плагин перепишет сам первым же циклом. */
	cellFsMkdir(GWM_QUEUE_DIR, 0777);
	cellFsRename(GWM_LEGACY_DIR "/queue.jsonl", GWM_QUEUE_DIR "/queue.jsonl");
	cellFsRename(GWM_LEGACY_DIR "/open.jsonl", GWM_QUEUE_DIR "/open.jsonl");
}

#endif /* GWM_MIGRATE_H */
