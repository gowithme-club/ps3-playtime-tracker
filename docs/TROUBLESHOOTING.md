# If something goes wrong

The installer answers almost everything: open **gowithme.club** in the Network
column. It shows whether the plugin is running and the console is linked, and
an error screen shows a code for support. Below is what only shows up in
notifications and files.

## The installer shows no code

| On screen | What to do |
|---|---|
| "Can't reach gowithme.club" | check the console's internet connection. If you block updates through DNS, let `gowithme.club` through |
| "Couldn't get a code" | try again in a minute |
| "Couldn't install the tracker" | free up space on the hard drive and try again |

If that does not help, write to [support on Telegram](https://t.me/gowithme_club_support)
and attach the code from the screen.

## Send a report

On a linked console, open the installer, press △ "Help", then R1 "Send a
report". The installer sends gowithme.club the plugin's status and queue, its
config without the key and the console's profiles, and shows a five-character
code. Send that code to [support on Telegram](https://t.me/gowithme_club_support):
we will see what the console sees without asking you for files.

## The console is linked, but the plugin is not running

The installer says in red: "The tracker isn't running." Restart the console,
and on HEN enable HEN too: the plugin starts by itself about half a minute after
the XMB appears.

## The XMB does not come up after a restart

Switch the console off with the power button and on again **without enabling
HEN**: no plugins load then. Then enable HEN, connect to the console over FTP
and delete `/dev_hdd0/plugins/gowithme.club.sprx`: a line in `autoexec.bat`
without the file loads nothing. To bring the plugin back, open the installer
again.

A sign of a hung XMB: the console answers ping, but webMAN and FTP are silent.
Only the power button helps.

## The console freezes while a game loads

The XMB and every plugin share one small pool of memory, and a starting game
takes most of it for some seconds. When it runs out, the whole console stops.
Games differ in how much they need, so some may start and others not.

Take out the plugins you do not use: they are listed in
`/dev_hdd0/boot_plugins.txt` and `/dev_hdd0/autoexec.bat`. Then restart the
console and start the game again. The `memory` line of `status.txt`
([below](#the-plugin-does-not-see-the-game-or-does-not-send-data)) shows what is
left on the XMB: the heaviest games need a little over 1100 KB.

On HEN two other things freeze or restart a console, with our plugin or without
it:

- webMAN's dynamic fan control. Its author
  [advises the manual mode](https://github.com/aldostools/webMAN-MOD/issues/466)
  on HEN: in webMAN's setup choose "Manual" instead of "Auto at".
- HEN itself, which [sometimes hangs](https://github.com/PS3Xploit/PS3HEN/issues/81)
  as it opens homebrew. Restart the console and try again.

If a game still loads only without our plugin, [send a report](#send-a-report) and
write to us which game it is.

## What the notifications mean

The notifications speak the console's system language; here they are in English.

| Notification | What it means |
|---|---|
| "gowithme.club started / 1.1.0 · profile" | the plugin is running, the server answered |
| "gowithme.club not connected / Reason (code)" | the first request to the server failed, reasons are in the table below |
| "gowithme.club has no token / Add gowithme.club.cfg" | the console is not linked: open the installer |
| "Console unlinked / Open gowithme.club to link it again" | the console was disconnected on the site, or the account deleted. It is shown once; after that the plugin is silent and keeps new sessions until the console is linked again. If you deleted only the installer, the plugin is still there: install it again and choose R1 "Settings", "Remove the tracker" |
| "gowithme.club / Starts with the console" | the plugin added itself to autostart |
| "Game / 47 min recorded / 12 h total" | the server accepted the session |
| "Game / 47 min, will send later" | the session is saved on the console and goes out when the connection is back; the queue survives power-off too |
| "Game / 47 min not recorded" | the server did not accept the session, retrying is pointless. Send us this notification |
| "New trophies: 3" | the trophies you earned reached the site: this many it had not seen |
| "gowithme.club isn't running / Delete the old gwm.sprx …" | a version before 1.1.0 is running alongside: open the installer, it moves the installation over |

The reason is on a separate line with the code in brackets; it is also added to
the session notifications:

| Reason | What it means |
|---|---|
| no network | the console's network did not come up |
| server not found | the name `gowithme.club` did not resolve: check DNS |
| no connection, connection lost, no reply | the server could not be reached or did not answer |
| bad reply | something else answered in place of gowithme.club, usually a router's or a provider's page about the internet; the data stays on the console |
| too many requests (429) | the server asks to wait, the plugin will retry by itself |
| server error (5xx) | a problem on our side, the data stays in the queue |

If you do not want notifications, open the installer, R1 "Settings", and turn
off "XMB notifications" (it writes `popups = false` to
`/dev_hdd0/plugins/gowithme.club.cfg`). The plugin works silently and still
counts and sends; the change takes effect within a minute.

## The plugin does not see the game or does not send data

Everything the plugin knows about itself is in
`/dev_hdd0/tmp/gowithme.club/status.txt`; through webMAN you can see it in a
browser: `http://<console-ip>/dev_hdd0/tmp/gowithme.club/status.txt`.

| Line | What it says |
|---|---|
| `updated` | the time of the last write, once a minute: if it is fresh, the plugin is alive |
| `memory` | how much of the memory plugins share is free; on the XMB, more than 1100 KB is what the heaviest games need to start |
| `console` | the console's name from its settings, as the site shows it; `-` if it could not be read |
| `language` | the console's system language as the setting gives it and the language of the notifications: `7 ru` |
| `account` | whose profile the plugin considers current; a dash means the console is on the user selection screen |
| `token` | `set` — the console is linked; `refused` — it was unlinked on the site: open the installer for a new code |
| `game` | the current game, a dash means the XMB |
| `heartbeat` | the time and code of the server's last reply, `200` means all is well |
| `queue` | how much unsent data is on disk |
| `sets` | trophy sets already sent and unchanged since |
| `sets_waiting` | trophy sets still to send, as of the last check on the XMB |
| `trophies` | when trophies were last sent and with what code |

The plugin leaves a game alone while it starts, so `game` shows it two or three
minutes later, counted from the start. If it is still a dash after that,
[send a report](#send-a-report) and write to us.

## Trophies do not appear on the server

Trophies are sent after you quit a game, not while it runs: up to six sets a
minute while the console is on the XMB, the set you just played first. If you
switch the console off from the game, they go after the next start. After
linking, every set is sent once; on a console with four dozen games that takes
about ten minutes on the XMB.
When the trophies went out is shown in the `trophies` line of `status.txt`.
