/* Переезд с имён до 1.1.0.
 *
 * До 1.1.0 плагин назывался gwm.sprx, конфиг — gwm.cfg, служебная папка —
 * /dev_hdd0/tmp/gwm. Новая версия забирает старое себе на старте, до первого
 * чтения: конфиг с токеном — переименованием, папку с неотправленной
 * очередью и снимком открытой сессии — переименованием целиком или, если
 * каталог не переименовался, по файлам. Строку автозагрузки переписывает
 * autostart.h после первого ответа 200.
 *
 * Сам gwm.sprx не трогаем: удаляет его человек (README, «Обновление»).
 *
 * Рядом с работающим старым плагином новый не встаёт вовсе
 * (gowithme_legacy_loaded): оба вели бы каждую сессию, а сервер различает
 * сессии по точному времени начала — оно у двух плагинов расходится на
 * секунды, и час игры превратился бы в два. Переезд при живом старом плагине
 * к тому же увёл бы у него из-под рук конфиг и очередь.
 *
 * Временный код: убрать вместе с GOWITHME_LEGACY_PLUGIN_PATH в autostart.h, когда
 * на сервере не останется PS3 с версией ниже 1.1.0.
 */

#ifndef GOWITHME_MIGRATE_H
#define GOWITHME_MIGRATE_H

#include <cell/cell_fs.h>
#include <sys/syscall.h>

#include "config.h"
#include "queue.h"

/* Имя модуля в SYS_MODULE_INFO у версий до 1.1.0. */
#define GOWITHME_LEGACY_MODULE "gwm_stats"

/* Загружен ли в vsh плагин до 1.1.0. Системный вызов 496 —
 * _sys_prx_get_module_id_by_name: id модуля положителен, ошибка отрицательна.
 * Любой другой ответ читаем как «нет» и работаем как обычно. */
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
