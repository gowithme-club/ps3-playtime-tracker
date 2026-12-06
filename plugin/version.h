/* The only place where the plugin version lives.
 *
 * Both the plugin itself (it shows it in the load notification)
 * and the Makefile take it from here, to put signed builds into dist/ under versioned
 * names. Rolling back to the previous version costs a console reboot, so
 * every working build is kept.
 */

#ifndef GOWITHME_VERSION_H
#define GOWITHME_VERSION_H

#define GOWITHME_VERSION "1.3.1"

#endif /* GOWITHME_VERSION_H */
