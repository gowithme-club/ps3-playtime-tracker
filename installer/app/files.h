/* Что установщик кладёт на диск консоли и забирает с него: сам плагин, его
 * конфиг с ключом, строку в autoexec.bat, страницу владельца.
 *
 * Пути и формат — плагина (plugin/config.h, plugin/autostart.h): установщик
 * пишет то, что плагин читает.
 */

#ifndef GOWITHME_FILES_H
#define GOWITHME_FILES_H

#include <stddef.h>

typedef struct
{
	char token[128];
	char host[96];
	unsigned port;
} settings_t;

/* Ключ и сервер из конфига плагина; без файла — gowithme.club:80 без ключа. */
void settings_read(settings_t *s);

/* Кладёт плагин из пакета на место. *changed — был ли он там другим или его
 * не было. 0 или код ошибки файловой системы. */
int plugin_copy(int *changed);

/* Ключ — первой строкой конфига: плагин читает только начало файла.
 * Остальные строки (свой сервер, уведомления) остаются. Пустой ключ убирает
 * строку. 0 или код ошибки. */
int token_write(const char *token);

/* Строка загрузки плагина в autoexec.bat webMAN: добавить, если её нет;
 * убрать вместе с файлом, если в нём больше ничего нет. */
int autostart_add(void);
void autostart_drop(void);

/* Страница владельца, услышанная при привязке, — для экрана привязанной
 * консоли при следующих запусках. */
void profile_read(char *out, size_t size);
void profile_write(const char *url);

/* Всё, что плагин и установщик оставили на диске, кроме самого установщика. */
void plugin_files_remove(void);

/* Обновление с плагина до 1.1.0: его конфиг с ключом и очередь переезжают на
 * новые имена, как их перенёс бы сам новый плагин (plugin/migrate.h), а
 * старый файл удаляется. Только после legacy_stop: работающий старый плагин
 * держит и то и другое. Уходит вместе с migrate.h. */
void legacy_adopt(void);

#endif /* GOWITHME_FILES_H */
