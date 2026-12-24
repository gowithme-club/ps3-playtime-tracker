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
	char account[64];       /* the name the config fixes for every profile; usually empty */
	int popups;             /* the plugin shows notifications in the XMB */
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

/* Sets popups in the config, right after the key: the plugin reads only the
  * start of the file, and takes the value up on its next cycle. Every other line
  * stays. 0 or an error code. */
int popups_write(int on);

/* The plugin's load line in webMAN's autoexec.bat: add it if missing, or give it
  * the wait this version puts before it; remove it along with the file if nothing
  * else is left in it. */
int autostart_add(void);
void autostart_drop(void);

/* The owner's page, heard at pairing, for the linked-console screen
  * on later launches. */
void profile_read(char *out, size_t size);
void profile_write(const char *url);

/* The profile open on the console under the name the plugin sends as account
  * (plugin/account.h): the config's fixed name, else the local user name of the
  * signed-in user. id: the console's own id for that profile, its folder under
  * /dev_hdd0/home ("00000001"), empty with the config's name. Empty when it
  * cannot be told. */
void foreground_account(const settings_t *s, char *out, size_t size, char *id, size_t id_size);

#define CONSOLE_PROFILES_MAX      16      /* users a PS3 can hold */
#define CONSOLE_PROFILE_ID_MAX    16
#define CONSOLE_PROFILE_NAME_MAX  64      /* GOWITHME_ACCOUNT_MAX */

typedef struct
{
	char id[CONSOLE_PROFILE_ID_MAX];      /* folder under /dev_hdd0/home */
	char name[CONSOLE_PROFILE_NAME_MAX];  /* as the plugin names it */
} console_profile_t;

/* Every profile on the console that has a name, at most max. -1 when the
  * config fixes one name for all of them, or no profile could be read: then
  * no list is sent rather than a wrong one. */
int console_profiles(const settings_t *s, console_profile_t *out, int max);

/* Minutes between the plugin's last accepted heartbeat and its last look
  * (status.txt, which it rewrites every cycle); -1 when it has delivered nothing. */
int sent_minutes(void);

/* Unpacks an update file over the program's own folder: a line "gowithme.club update 1", then
  * for each file a line "<size> <path>" and its bytes. Every file lands under a
  * temporary name first and they change places together. 0 or an error code. */
int update_apply(const unsigned char *data, size_t size);

/* A file of the report a player sends from help: its name as support reads
  * it, and its text in a malloc buffer; NULL when the console has no such file. */
typedef struct
{
	const char *name;
	char *text;
} report_file_t;

#define REPORT_FILES_MAX 8

/* What support would otherwise ask the player for: the plugin's status, queue
  * and open sessions, its config without the key, the loader's lists, and each
  * profile folder with the name its file and the registry give it. The count
  * filled, at most max; report_free gives the texts back. */
int report_gather(report_file_t *files, int max);
void report_free(report_file_t *files, int count);

/* Everything the plugin and the installer left on disk, except the installer itself. */
void plugin_files_remove(void);

/* Update from the plugin before 1.1.0: its config with the key and the queue move to the
  * new names, as the new plugin itself would move them (plugin/migrate.h), and the
  * old file is deleted. Only after legacy_stop: a running old plugin
  * holds both. Goes away together with migrate.h. */
void legacy_adopt(void);

#endif /* GOWITHME_FILES_H */
