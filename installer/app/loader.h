/* The plugin in XMB memory: whether it runs, start it, stop it, without
  * rebooting the console.
 *
  * XMB plugins live in seven slots kept by the payload (PS3HEN or Cobra),
  * and it also loads and unloads them via syscall 8 from any process, including
  * ours. webMAN is not needed for this: its load commands depend on the
  * edition and version, while the syscall answers with a real error code.
 *
  * Opcodes and error codes are from the PS3HEN 3.5.0 sources (payload/syscall8.h,
  * payload/modulespatch.c) and Cobra 8.5, where they match.
 */

#ifndef GOWITHME_LOADER_H
#define GOWITHME_LOADER_H

/* Whether the payload answers slot queries. Without it the plugin starts only
  * at the next console boot. */
int loader_available(void);

/* The slot where our plugin sits, or -1. */
int plugin_slot(void);

/* 0: the plugin is running (already was or was just started), otherwise the payload's
  * error code. */
int plugin_start(void);

/* 0: the plugin is no longer in memory, otherwise an error code. */
int plugin_stop(void);

/* The same for the plugin before 1.1.0 (gwm.sprx): it makes way for the new one. Goes away
  * together with plugin/migrate.h. */
int legacy_stop(void);

#endif /* GOWITHME_LOADER_H */
