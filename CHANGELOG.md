# Changelog

## 1.4.0

- Changed the plugin to take less memory and to leave the disk and the network alone while a game starts.
- Changed notifications to appear only on the XMB, never over a game.
- Changed trophies to go to the site after you quit a game, not while you play.
- Added Settings (R1 on the main screen): turn XMB notifications on or off, link again or remove the tracker.
- Changed trophy notifications to one after a game: how many new trophies reached the site.
- Added the session notification after a console switched off from a game comes back on.
- Changed an unlinked console to say so once and then stay quiet; the installer shows a new code at once.
- Changed the tracker to check the console once a minute instead of every ten seconds.
- Changed trophies to be sent once per set, not again after every console start.
- Fixed a new console showing no profile on the site until its first game.
- Added a note after linking: what the tracker sends when you quit a game, and that old trophies carry over while earlier playtime can't.
- Reworded the welcome screen to say what the tracker records.
- Changed the GitHub caption in Help to the repository's name.
- Added Send a report to Help: support sees what the console sees from a five-character code.
- Fixed games not being recorded on a profile the console names only in its settings.
- Changed the plugin to start about half a minute after the XMB appears.
- Changed an update to start once the console restarts.
- Changed Link again to keep the console linked until the new code is entered.
- Fixed a session sometimes being counted twice.
- Fixed sessions being lost when a router or a provider answered instead of the site.
- Fixed removing the tracker leaving a plugin after it in `autoexec.bat` without its wait for the XMB.

## 1.3.2

- Fixed the name overlapping the icon.

## 1.3.1

- Added the console's name to your settings on the site.

## 1.3.0

- Added a separate link for every profile on the console.
- Added self-update to the installer.
- Added your hours, games and trophies to the linked screen.
- Changed the screens to match PS5 and Switch.
- Moved gowithme.club to the Network column.

## 1.2.0

- Added every language the PS3 offers.

## 1.1.0

- Added an installer that links the console by a code at [gowithme.club/ps3](https://gowithme.club/ps3).
- Renamed the plugin, its config and folder to gowithme.club.
- Added migration from an old version, without a reboot.
- Added the firmware and PS3HEN version to your settings on the site.
- Added recognition of a console linked again: it keeps its history.
- Changed linking to take effect within ten seconds.
- Added notifications in Russian.
- Added the per-game total to the session notification.
- Fixed trophy notifications on a console with a lagging clock.
- Fixed sessions lost to a shutdown mid-write, a full disk or a clock set back.

## 1.0.1

- Renamed the app to gowithme.club, with the site's mark as its icon.

## 1.0.0

- Fixed the session lost when the console is switched off mid-game.
