/* What the installer puts on the console's disk and takes from it: the plugin itself, its
  * config with the key, a line in autoexec.bat, the owner's page.
 *
  * Paths and format are the plugin's (plugin/config.h, plugin/autostart.h): the installer
  * writes what the plugin reads.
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

/* Key and server from the plugin's config; without a file, gowithme.club:80 with no key. */
void settings_read(settings_t *s);

/* Puts the plugin from the package in place. *changed says whether it was different there or
  * missing. 0 or a filesystem error code. */
int plugin_copy(int *changed);

/* The key goes on the first line of the config: the plugin reads only the start of the file.
  * Other lines (own server, notifications) stay. An empty key removes the
  * line. 0 or an error code. */
int token_write(const char *token);

/* The plugin's load line in webMAN's autoexec.bat: add it if missing;
  * remove it along with the file if nothing else is left in it. */
int autostart_add(void);
void autostart_drop(void);

/* The owner's page, heard at pairing, for the linked-console screen
  * on later launches. */
void profile_read(char *out, size_t size);
void profile_write(const char *url);

/* Everything the plugin and the installer left on disk, except the installer itself. */
void plugin_files_remove(void);

/* Update from the plugin before 1.1.0: its config with the key and the queue move to the
  * new names, as the new plugin itself would move them (plugin/migrate.h), and the
  * old file is deleted. Only after legacy_stop: a running old plugin
  * holds both. Goes away together with migrate.h. */
void legacy_adopt(void);

#endif /* GOWITHME_FILES_H */
