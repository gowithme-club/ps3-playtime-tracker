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
 * Временный код: убрать вместе с GOWITHME_LEGACY_PLUGIN_PATH в autostart.h, когда
 * на сервере не останется PS3 с версией ниже 1.1.0.
 */

#ifndef GOWITHME_MIGRATE_H
#define GOWITHME_MIGRATE_H

#include <cell/cell_fs.h>

#include "config.h"
#include "queue.h"

#define GOWITHME_LEGACY_CONFIG_FILE "/dev_hdd0/plugins/gwm.cfg"
#define GOWITHME_LEGACY_DIR         "/dev_hdd0/tmp/gwm"

static void gowithme_migrate_legacy(void)
{
	CellFsStat st;

	if(cellFsStat(GOWITHME_CONFIG_FILE, &st) != CELL_FS_SUCCEEDED
	   && cellFsStat(GOWITHME_LEGACY_CONFIG_FILE, &st) == CELL_FS_SUCCEEDED)
		cellFsRename(GOWITHME_LEGACY_CONFIG_FILE, GOWITHME_CONFIG_FILE);

	/* Новая папка уже есть — значит, переезд был, а старая папка, если
	 * она снова появилась, принадлежит работающему рядом gwm.sprx. */
	if(cellFsStat(GOWITHME_QUEUE_DIR, &st) == CELL_FS_SUCCEEDED) return;
	if(cellFsStat(GOWITHME_LEGACY_DIR, &st) != CELL_FS_SUCCEEDED) return;

	if(cellFsRename(GOWITHME_LEGACY_DIR, GOWITHME_QUEUE_DIR) == CELL_FS_SUCCEEDED) return;

	/* То, что нельзя потерять: неотправленное и сессию, оборванную
	 * выключением. Статус плагин перепишет сам первым же циклом. */
	cellFsMkdir(GOWITHME_QUEUE_DIR, 0777);
	cellFsRename(GOWITHME_LEGACY_DIR "/queue.jsonl", GOWITHME_QUEUE_DIR "/queue.jsonl");
	cellFsRename(GOWITHME_LEGACY_DIR "/open.jsonl", GOWITHME_QUEUE_DIR "/open.jsonl");
}

#endif /* GOWITHME_MIGRATE_H */
