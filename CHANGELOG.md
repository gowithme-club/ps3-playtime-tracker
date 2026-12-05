# Changelog

## 1.3.0

**Every profile on the console links its own.** When someone else is signed in
to the PS3, the installer greets them by name and shows a code and a QR code
that link their PlayStation profile to their own page on the site. Their games
stop going unseen, and the owner's page stays the owner's.

**The installer updates itself.** When a new version is out, it shows what
changed and, on one press, downloads it, checks it and starts the new version,
which installs its plugin. "Later" keeps the offer next to the version number.

**What the console has recorded.** The linked screen shows the hours, games and
trophies your profile recorded from this console, a QR code of your page with
its address, and says the tracker keeps running after you close the installer.

**New screens.** The installer looks like the ones for PS5 and Switch: the same
type, colours and layout, a two-page welcome, and help with QR codes for
Telegram, Discord and GitHub.

**gowithme.club sits in the Network column.** The installer is listed with
the network applications instead of among the games. Installing the new package
over the old one moves it.

**The installer's screen survives a screenshot.** Taking a screenshot from the
in-game XMB could leave the installer's screen black, or flickering, until
something on it changed. Every frame now carries the whole picture.

## 1.2.0

**Every language the PS3 offers.** The notifications and the installer's
screens follow the console's system language: English, Russian, Japanese,
French, Spanish, German, Italian, Dutch, Portuguese, Korean, Chinese
(Traditional and Simplified), Finnish, Swedish, Danish, Norwegian, Polish,
Portuguese (Brazil) and Turkish. The installer draws them with the console's
own fonts. `status.txt` gains a `language` line: the system language as the
setting gives it and the one the notifications use.

## 1.1.0

**An installer instead of FTP and a token.** The release is a package,
`gowithme.club.pkg`: install it through Package Manager and open it from the
"Game" section. The program puts the plugin in `/dev_hdd0/plugins`, starts it
without a reboot, shows a six-digit code with a QR code, and once the console is
linked at [gowithme.club/ps3](https://gowithme.club/ps3) writes the key to the
config and a line to `autoexec.bat`. Opened again, it shows whether the plugin
is running, lets you link the console anew and remove the plugin: removal
deletes the plugin's files, its data and its own line in `autoexec.bat`, and
leaves other lines alone. To update, install the new package over the old one.

**The plugin is called gowithme.club.** The file is `gowithme.club.sprx`, the
config is `gowithme.club.cfg`, the working folder is `/dev_hdd0/tmp/gowithme.club`,
and notifications say "gowithme.club" instead of "gwm-stats".

**Updating from an old version migrates by itself.** The installer stops the
running `gwm.sprx` and deletes it, renames `gwm.cfg` with the token, picks up the
unsent queue and the open-session snapshot from `/dev_hdd0/tmp/gwm`, and
replaces the `gwm.sprx` line in `autoexec.bat` with its own, leaving a disabled
line disabled. No console reboot is needed. A plugin loaded by hand next to a
running old one does nothing and shows "gowithme.club isn't running / Delete
the old gwm.sprx…": otherwise every session would reach the server twice.

**The site sees what is installed on the console.** The heartbeat carries the
firmware and the payload: in PS3 settings, parentheses appear such as "(4.92,
PS3HEN 3.5.0)", as for Switch and PS5. It is read the same way as in vsh_menu
from webMAN MOD (`plugin/system.h`).

**The console is recognized when it reconnects.** The heartbeat carries an
anonymous console identifier, a hash of its PSID, as in the PS5 and Switch
trackers: on a new link the site gives the console its previous device with its
history back instead of creating a second one. The PSID itself never leaves the
console, and the plugin does not read the IDPS (`plugin/console_id.h`).

**A link is picked up within ten seconds.** The plugin rereads
`gowithme.club.cfg` on every poll cycle instead of once every five minutes, and
notices not only a key that appeared but a replaced one: after linking and
relinking, no console reboot is needed.

**Notifications in plain language, in Russian.** On a console whose system
language is Russian the plugin speaks Russian, on others English, in the same
words as the PS5 and Switch trackers: "gowithme.club started / 1.1.0 · profile",
"Demon's Souls / 47 min recorded". Lines are short so the toast does not wrap
them itself. On load there is a single notification: "hb: 200" and "clock offset
sec" are no longer shown, and if the first request to the server failed, the
plugin names the reason: "gowithme.club not connected / Token rejected (401)".

**A per-game total in the session notification.** After a session is recorded,
the plugin shows how much you have played that game in total: "Demon's Souls /
47 min recorded / 12 h total", as in the PS5 and Switch trackers. The number comes in the server's reply to the
session upload. From the same reply the plugin sees whether the server accepted
the session: for a homebrew store, which does not count as a game, there is no
notification.

**Trophies on a console with a lagging clock.** A set whose file was dated later
than the console clock (a clock reset after the battery died) was always treated
as "just recorded" and went to the server again every ten seconds, and trophy
notifications never turned on. Now such a set is marked like any other.

**A more reliable session queue.**
- A line cut off by a shutdown no longer drags the others down with it: before,
  the server rejected the whole batch because of it, and the batch was thrown
  away entirely.
- If the rest of the queue could not be rewritten (disk full), the queue stays as
  it was; before, a truncated file took its place.
- A shutdown exactly between deleting the queue and renaming the temporary file
  no longer loses it.
- A session during which the console clock was set back is sent using the last
  snapshot instead of being lost with a negative duration.

**Error codes in `status.txt` are signed.** "No connection" was written as
18446744073709551613 instead of -3.

**The list of data sent, in the README, now matches the code.**

## 1.0.1

**The app is called gowithme.club.** In the XMB and on the status screen it is
"gowithme.club" instead of "GWM Stats", and the icon is the site's mark instead
of the magenta "GWM". The title ID and the paths on the console are unchanged:
the update installs over the old version.

## 1.0.0

First public release in [gowithme-club/ps3-playtime-tracker](https://github.com/gowithme-club/ps3-playtime-tracker).

**Shutting down in the middle of a game no longer loses the session.** A session
went to the queue only on exit to the XMB, and a console switched off straight
from a game never reaches the XMB with the plugin running: the evening stayed on
the server as trophies without play time.

Now, on every poll cycle, the open session is written to
`/dev_hdd0/tmp/gwm/open.jsonl` as a ready queue line; on the next load the
snapshot found there goes to the queue with its end at the last cycle. The loss
is at most ten seconds. The snapshot is written with corrected time, to survive
a clock reset on power loss as well.

The shifting of timestamps moved to `isotime.h` (`gwm_times_shift`): both queue
sending and snapshot recovery now use it, and the host test of offline time
checks the function itself, not a copy of it. A new test,
`tests/checkpoint_test.c`, covers parsing a snapshot, including a truncated one,
and the time between launches round trip.

## 0.10.27

**It introduces itself to the server more briefly.** `X-Client-Version` is now
the bare version (`0.10.27`) instead of `gwm-stats-ps3/0.10.27`: the server
shows it on /health on one line with the device, which already names the
platform, and the result was "PS3 · gwm-stats-ps3/…". The client name moved to
`User-Agent`, which did not exist before: `ps3-plugin/0.10.27`, in the same form
as `switch-plugin/<version>` for the Switch module. The server treats both
headers as optional, and they only change the label on /health.

## 0.10.26

**The plugin adds itself to autostart.** The line in `/dev_hdd0/autoexec.bat`
was the only installation step where a person had to edit a system file by
hand, with Windows line endings and an eye on other plugins already living
there. The plugin runs inside vsh and reaches that file itself
(`plugin/autostart.h`).

It is added **after the first `200` reply from the server**, whenever that
happens: by then it is proven that the plugin came up, the token is right and
the network is there. Earlier than that would mean loading, on every console
boot, a module nothing is known about. Not only at startup: the console network
may come up later than the plugin, and the token may appear in the config after
loading, and then the single attempt at startup would never happen at all. There
is one attempt per launch: after the server's reply the file does not change
under us.

Other people's lines are left alone: the plugin's own line is appended at the
end, not in place of anything. It is not appended a second time, however many
times the plugin restarts; a line commented out by hand is counted as its own
and not revived. A file that did not fit in the buffer (2 KB) is not rewritten at
all: better not to register than to cut off someone else's autostart at the
buffer boundary. If the file does not yet contain `wait xmb`, a full block with
the wait is written: loading the plugin early crashes the console.

The write goes through a temporary file with a rename, as in `queue.h`. If the
rename failed and the old file is already gone, the new contents (including
other people's lines in full) are written in its place directly: we must not
leave a person without `autoexec.bat`.

Disabled with `autostart = false` in `gwm.cfg`. It is also needed for rollback:
if the plugin once crashed the XMB and the line was removed by hand, without
this key the next manual load would write it back.

Building the new contents is separated from the file operations and covered by a
host test (`tests/autostart_test.c`). The instructions lost the step of editing
the system file.

0.10.24 and 0.10.25 are the same work in an intermediate form (without the
direct write after a failed rename, and with a single attempt to register at
startup).

## 0.10.23

**Notifications can be turned off: `popups = false` in `gwm.cfg`.** The plugin
keeps counting and sending, silently. They are on by default: someone who has
just installed the plugin should see that it is alive without opening
`status.txt`.

An unrecognized value leaves the previous setting: a typo like `fasle` must not
silently turn off something nobody asked to turn off. `true/false`, `yes/no`,
`on/off`, `1/0` are accepted in any case.

Config parsing was also separated from reading the file and covered by a host
test (`tests/config_test.c`), modeled on `http.h`. Before that, `gwm.cfg` was
checked by nothing, although a person edits it in Notepad and an error shows
only on the console.

## 0.10.22

**The plugin is now `gwm.sprx`, not `gwm_stats.sprx`.** `gwm.cfg` sits next to
it, and the different names read as files from different projects. The build
puts `dist/gwm-<version>.sprx`. The module name inside `SYS_MODULE_INFO` is
untouched: vsh sees it, not a person.

The code did not change; the version was raised so the artifact's name and its
contents do not diverge.

Documents were sorted by purpose: `docs/INSTALL.md` is installation only, all the
"what to do if" guides moved to `docs/TROUBLESHOOTING.md` (including the
decoding of the codes from notifications), and the status screen went to
`docs/status-app.md` and was removed from the instructions entirely until it
launches.

## 0.10.21

**The plugin says how a session ended.** Until now it spoke only on load and
then stayed silent: whether a session closed, whether it reached the server,
whether the trophies arrived was visible only in `status.txt` or in the server
logs, which a person with a console may not have.

Now on leaving a game a toast shows the title, the duration and the fate of the
record: a good moment, the person is already in the XMB. Messages are two-line:
`vshtask_notify` accepts `\n` and stretches the box to fit, as webMAN does on
load. The layout and the full list of what is shown are in the README section
"What the plugin says in the XMB".

Three things mean this is more than a single `show_msg` call:

- a closed session **had nowhere to be read from** before: closing wipes it
  entirely, and the message is built in the poll loop. `session.h` keeps a
  snapshot of the last closed one;
- the return value of `gwm_session_update()` is true **at the start of a game**
  too: showing something on it would congratulate the player on launching;
- "sent" is written only if the queue is empty after sending: a batch is limited
  to four kilobytes, and with accumulated offline data the session that just
  closed might not have made it into the batch, and `200` would then be about
  other records.

**Trophies report the fact of sending, not the fact of a trophy.** The popup
about the trophy itself is shown by the XMB, and duplicating it is pointless and
impossible: `TROPUSR.DAT` has no names, only numeric ids. Notifications turn on
after the first idle round, otherwise a console reboot would produce a popup
every ten seconds for about seven minutes while all the sets are resent, and a
failure is shown once per series, not every minute of retries.

**Response codes became words.** `bad token (401)`, `no connect (-3)`,
`server error (503)`: a word for the person, the number for an issue. The
difference between "queued" and "dropped" is real: `400` and `413` clear the
queue, and the data exists nowhere after them.

The texts moved to `plugin/msg.h` and are covered by `tests/msg_test.c`: a
person reads the format in front of the TV, and checking it on the console costs
a reboot.

Also, the startup delay was reduced from twenty seconds to ten: the plugin loads
from `autoexec.bat` after `wait xmb`, so waiting twice as long is pointless.

**The session notification is shown on the next cycle, not immediately.**
Showing it at the moment the session closes loses the race with the black
game-to-XMB transition screen, and the toast vanishes unnoticed. The technique
is borrowed from PS3PlaytimeTracker, where the same race is described in a
comment on `notify_pending`.

Toast behavior: `\n` breaks a line, the box wraps the text itself at 28
characters and does not truncate it at least up to a hundred.

0.10.16 – 0.10.20 are intermediate builds of the same work.

## 0.10.8 – 0.10.15

**Diagnostic builds of the app.** The status screen still does not launch: a
black screen and a return to the XMB, cause not found.

The `make -C app` targets `probe`, `hello` and `udp` appeared: the probes go
through the same packaging and signing path as the app, otherwise the wrong
thing would be checked.

## 0.10.7

**The status showed whoever signed in first.** The `account` field came into
`gwm_status_write()` as a snapshot taken once when the plugin loaded, and missed
a profile switch: the status showed the first user, while trophies at the same
time went out from the current profile's directories, since the walk goes over
the current profile and rereads the name itself. Exactly the field used to catch
such a mismatch was lying.

Now the name is determined inside `gwm_status_write()` itself, every cycle, by
the same rule as for sessions and trophies: an explicit name from `gwm.cfg`
takes precedence, otherwise the current profile through vsh. The snapshot at
load remains only in the XMB notification, where it belongs.

A dash instead of a name is now a reading too: there is no current profile, the
console is on the user selection screen, and the trophy walk idles meanwhile
(`gwm_current_user_number()` returns 0). Before, this state looked like the name
of the first user and suggested the plugin was looking in the wrong place.

## 0.10.6

**The icon overlapped the label.** The `ICON0.PNG` canvas stayed 320×176, but
the artwork is now a 176×176 square in the center with transparent margins. The
XMB puts the title at a fixed offset, and a mark filled across the whole canvas
width slid under the text. PKGi, which sits in the same "Network" column, has an
opaque 174×174 square in the center and transparent edges: this is the same.

## 0.10.5

**The app package was built with an old EBOOT.**
The `pkg` rule signed `build/gwm_stats_app.elf`, a file it did not create
itself. It remained from the very first build (whose `%.self` managed `strip` and
`sprxlinker` and failed on the CEX signature) and had not changed since.

Now the rule itself performs both steps of the standard `%.self`, `strip` and
`sprxlinker`, and signs the result.

A make trap also surfaced: a simple command without shell metacharacters is run
by make without a shell and looked up in the `PATH` make itself started with, not
the one the Makefile exported to recipes. With a working toolchain this gives
"make: ppu-strip: No such file or directory". The package tools are specified by
absolute paths.

## 0.10.4

**The app did not come up: a black screen for 5–10 seconds and a return to the
XMB.** That is all that is known from outside: there is no stdout and no
debugger on the console. So a log was added to it, `/dev_hdd0/tmp/gwm/app.log`:
a mark after each initialization step (NoRSX, Background, Object, Font), after
the first background, the first `Printf` and the first `Flip`, then every tenth
frame, and the reason for leaving the loop. The file is opened and closed on
every line: a crashed process writes nothing more, and the last line shows how
far it got.

There is also a green rectangle drawn without a single glyph: if it is on screen
and the text is not, the font is to blame, not output as a whole.

**The icon and label are branded.** `ICON0.PNG` is built from the service mark
(magenta `#FF3AEB`, a white "GWM" with an underline); the source is in
`app/icon0.svg` and the rebuild recipe is in `app/Makefile`. The label under the
icon is now `GWM Stats <version>`.

The app build is fixed as well: `make -C app` without `PS3DEV` in the
environment failed on "NoRSX.h: No such file or directory", and without the
toolchain in `PATH` on "ppu-g++: No such file or directory". The Makefile now
supplies both paths itself, as it already did with `PSL1GHT`.

## 0.10.3

**The status screen moved from "Games" to "Programs"**, and the version is now
visible before installation.

The package is built as `gwm_stats_app-<version>.pkg`, and under the icon in the
XMB it says `gwm-stats <version>`: installing a package is two blind clicks, and
afterwards you need to be able to say what exactly is on the console now. The
version comes from `plugin/version.h`, so it is shared by the plugin and the
app.

`CATEGORY` in `PARAM.SFO` is `CB` instead of `HG` (its own template,
`app/sfo.xml`). On consoles with the folder XMB, the "PlayStation®3" folder is
assembled by the query "all `HG` minus a Title ID blacklist", while the
"Programs" folders are whitelists; `HG` therefore falls through to games. With
`CB` the app is simply not selected there, but passes the whitelists, which is
how PKGi lives.

Also recorded then: **do not add exceptions to
`/dev_hdd0/hen/gps3.xml`**. One extra condition in that query (the 22nd to the
existing 21) hangs the console dead when the "PlayStation®3" folder is opened:
neither the XMB, nor webMAN, nor FTP responds, and only the power button helps.
Lists in `ghb.xml` hundreds of conditions long work fine, so it is not about
length but about this particular query. One more observation from the same
place: the XMB keeps the parsed list in memory from boot, so rolling back the
file does not help until a reboot.

## 0.10.2

The plugin stopped counting its own status screen as a game. Detection sees any
homebrew as a game, and a person who opened the status to check whether the
plugin works would get a session on the server with the game "gwm-stats", the
longer the longer they look at it. `GWM_OWN_TITLE_ID` in `game.h` must match
`APPID` from `app/Makefile`.

## 0.10.1

`started` in the status file turned out **later** than `updated`: a start time in
the future relative to the last record.

The timestamp was set before the first request, that is, before the clock
correction was learned, and stayed raw forever, while everything else was
written with the correction. On a console running a minute fast, the gap was
exactly that minute. Fixed with the same technique already applied to sessions:
store the raw tick and add the correction on output.

## 0.10.0

**The plugin now leaves traces on the console.** Until now there were none at
all: no logs, no window, no way to ask "are you running?".

Now there is `/dev_hdd0/tmp/gwm/status.txt`, rewritten in full every cycle:

```
version = 0.10.2
updated = 2026-08-17T15:13:45Z
account = SamplePlayer
server = gowithme.club:80
token = set
clock = -60s
game = BCAS25005 Final Fantasy XIII
heartbeat = 2026-08-17T15:13:15Z 200
trophies = 2026-08-17T15:09:03Z 200 NPWR01216_00
queue = 0
sets = 12
```

The format is `key = value`, as in `gwm.cfg`: parsed in three lines and readable by
a person straight over FTP. The `updated` field is the sign of life. The token is
not written, only the fact that it is set: the file is visible over FTP and
shown on screen. Values are ASCII only: they are drawn by the PS3 app, which has
no font with Cyrillic yet.

Control characters in values are replaced with a space. This is not
overcaution: a game title contains a real line break (`Uncharted 3: Drake's
Deception\nGame of the Year`), and writing it raw is impossible: the file would
fall apart into two fields.

## 0.9.0

A trophy reached the server on average a quarter of an hour after it was earned,
and in the worst case forty minutes. Not because of slow sending: the plugin
simply did not know that anything had changed, and found out in the most
expensive way.

How it was: a full pass over the sets once every half hour, one set per
ten-second poll cycle. Each set was opened and parsed in full: the header, then
`lseek` and a 112-byte read for every trophy block, for all blocks, not only the
earned ones. On a profile with twelve sets this is **622 reads, 148 KB from disk
and five POSTs with exactly the same bodies as half an hour before**. A set with
no earned trophy at all was parsed in full in order to send nothing:
`NPWR00214_00` is 66 wasted reads every half hour, for years. And a full round
stretched to two minutes, and on a profile with forty-three sets to seven.

What changed: there are now marks of parsed sets, a pair (size, `mtime`) at the
time of the last full parse, `plugin/trophy_cache.h`. If it matches what
`cellFsStat` shows, the file was not touched and there is nothing to open. A
round over unchanged sets now costs one `stat` per set, so the schedule is gone
entirely: the check runs every poll cycle, and the control pass once every half
hour is no longer needed. The expensive part is still one per cycle: the first
changed set is parsed, so that game detection is not blind.

```
                          was               now
trophy → server           up to 30+ min     ~10 s
round over sets           2 min (12 sets)   one stat per set
reads per round           622               0 while nothing changed
POSTs per round           5                 0 while nothing changed
```

The mark is set even when there was nothing to send: in that state the file is
parsed. On open and read errors it is not set, as they are transient.

Response codes are handled as for the session queue: `200` is accepted, `400` and
`413` also mark the set as parsed (the body will not get any better, and without
the mark a set the server consistently refuses would be reread forever). On
`401`, `429`, `5xx` and network errors the set stays unmarked, but the next
attempt does not follow at once: a minute is observed, by the same tick as the
session queue retries. Without this pause, frequent polling would backfire: with
a wrong token the plugin would hit the server every ten seconds instead of the
former once per half hour.

Two more things on which this would silently break, both closed:

- **`mtime` on the PS3 is accurate to a second, and the size does not have to
  change.** A trophy earned in the same second in which we finished reading the
  file would give exactly the same pair (size, `mtime`), and the set would be
  considered sent forever, with no error in the log and no retry. So a file
  younger than two seconds is not marked: it is reread on the next cycle. The
  cost is one extra parse.

- **A set that failed to send stays unmarked.** Without a cursor it would be
  picked again and again, and the other sets would not reach the server at all:
  with the server down this would jam the upload on the very first set. The
  cursor moves regardless of the outcome of the send, and the round closes.

The mark key is the profile and the set together: the same `setId` occurs on
different profiles, and a shared mark would pass off someone else's set as sent.

The marks live in memory only. After the plugin reloads, the table is empty and
all sets are parsed again: the startup pass is meant to be full, and it picks up
trophies earned while the plugin was not running.

A flag of its own, "this trophy has been uploaded", was deliberately not
introduced. It removes not a single read: to tell which trophies are new, the
file has to be parsed in full anyway. It would save only bytes in the body of the
set that has already changed, and the body is under four kilobytes. But it would
need state for each "set + trophy number" pair and would break the decision to
send the full state of a set and diff it on the server: with deltas a lost
request means a trophy lost forever.

## 0.8.0

Two bugs.

- **the profile name in trophies was taken from a snapshot made when the plugin
  loaded**, while the trophy directory was chosen by the current profile at the
  time of the pass. After a profile switch the plugin read one person's files and
  signed them with another's name, while sessions went out under the right name.
  On the server the dedup key includes `account`, so this split one player into
  two: a game would be credited to one, and the platinum earned in it to the
  other.

  Now the name is taken in the same place as the files, from the directory being
  read. An explicit value from `gwm.cfg` still takes precedence, as with
  sessions;

- **unloading the plugin could take a minute and a half and hang the XMB.** The
  worker thread checked the stop flag only at the start of an iteration, and
  inside an iteration there are session sending, a heartbeat and a trophy
  request, each with fifteen seconds to send and receive, plus ten seconds of
  sleep at the end. All that time `unloadprx` held the vsh thread, and then
  `finalize_module` freed the module's memory, possibly from under code that was
  still executing.

  What changed: the sleep goes in one-second slices with a flag check; on stop,
  network work is skipped instead of sitting out its timeouts; the thread
  confirms its exit with a separate flag, and the module's memory is freed only
  after the confirmation (or a five-second wait, since hanging forever is worse)
  plus a one-second pause. Unloading now takes about a second and a half.

## 0.7.1

An `X-Client-Version: gwm-stats-ps3/<version>` header on every request.

The server takes it from the heartbeat and shows it in the device line on
`/health`. The header is optional (everything works as before without it), but
the plugin will end up on consoles that cannot be reached, and when a bug report
arrives this is the only way to learn which build is there.

The version comes from `version.h`, that is, from the same place as in this
file. The server's limits, no longer than 32 characters and printable ASCII only,
are checked by a host test on the string itself, not on how it is fitted in:
`GWM_CLIENT_ID` is assembled from the version, and with a three-digit version
the ceiling does not go anywhere.

## 0.7.0

Offline: a console can sit for a week at a summer house without a network, and
the whole of that catch must arrive intact.

- **the queue is written in raw console time, and the correction is added on
  sending.** Before, the timestamp was formed at the moment the session closed,
  but the clock correction comes with the `Date` header, that is, only together
  with a server reply. Without a network it cannot be obtained, and the whole
  week would be recorded with console clock time forever. On a console with a
  live battery that is a minute of discrepancy, and on a console with a dead
  CR2032, the usual PS3 ailment where the clock resets on every power loss, the
  whole catch would go out with dates from the 2000s.

  Now a session stores the raw tick, and the timestamps are assembled at the
  moment of use: in the heartbeat with the correction, in the queue without it.
  Before a batch is sent, the timestamps are shifted in place: they have a fixed
  width, so there is no need to rebuild the line or parse JSON. The case "the
  clock jumped while the console stood without a network" cannot be fixed by
  anything: the console has no such information;

- **the conversion of a timestamp back to a tick** is written in integer
  arithmetic (Hinnant's algorithm), not through `cellRtc`, otherwise it could not
  have been tested on the host. The epoch is checked with real ticks taken from a
  trophy file of a live console: a mismatch with `cellRtc` would mean time
  drifting apart, and the test catches it at once;

- **the safeguard against unbounded queue growth is connected.** The constant
  `GWM_QUEUE_MAX_BYTES` was declared in the very first version with a comment
  about "the server unreachable for weeks", but was used nowhere; the compiler
  says nothing about that. On reaching the ceiling the queue stops accepting new
  entries instead of discarding old ones: what has accumulated has already
  survived console shutdowns and deserves delivery more than the next line.

## 0.6.2

Trophies: `POST /ingest/v1/trophies`, the fourth and last endpoint of the
contract.

- **parsing `TROPUSR.DAT`** (`plugin/trophy.h`). The file is not encrypted and
  lives in `/dev_hdd0/home/<profile>/trophy/<NPWR…>/`. The layout matched the
  description from apollo-ps3, but with two corrections found only on real files
  from a console: a table entry takes 32 bytes, not 28, and the size in a block
  header does not include the 16 header bytes themselves, so the step between
  blocks is `size + 16`. By the formal description the walk ran into garbage on
  the very first entry;
- **`TROPCONF.SFM` is not parsed**: by the server's document, titles, grades and
  icons are enriched through PSN by `setId`. That is why the body has no `title`
  field either: the plugin does not know which game a set belongs to, and
  putting the current game's title there would mislabel other games' sets;
- **a walk of one set per poll cycle.** A full pass over four dozen sets is tens
  of seconds with file stability checks and requests; done all at once, it would
  have blinded game detection for that time. The cursor advances one set per ten
  seconds, and polling does not stop;
- **when we send:** all sets on plugin load (the document recommends it, and it
  also covers the case "trophies were earned while the plugin was not running"),
  then right after leaving a game and with a control pass once every half hour;
- **the file is read only once it has settled:** `TROPUSR.DAT` is written at the
  moment a trophy is received, so size and mtime are compared twice in a row;
- the time of receipt is the console's RTC tick, with the same clock correction
  applied as to session timestamps.

0.6.0 and 0.6.1 are intermediate builds of the same work: in 0.6.0 the walk was
event-driven only, and 0.6.1 added the pass on load.

## 0.5.2

- the clock is synchronized **before** entering the poll loop: before, a session
  that closed within the first half minute after boot got uncorrected timestamps.

  The first heartbeat itself still goes out with console time: that is exactly
  how the plugin learns the server time, and there is nothing to correct it
  with. This is harmless: by the contract `sentAt` does not affect logic and is
  needed only to watch drift. What matters is that **session** timestamps are
  always correct;
- the heartbeat goes out immediately on a game change, not only on the timer:
  otherwise the dashboard learns about a game starting up to a minute late. A
  technique from gwm-stats-switch.

## 0.5.1

Hysteresis for the clock correction, borrowed from gwm-stats-switch.

Both the `Date` header and the console clock have one-second resolution and are
measured with a gap, so even synchronized clocks give an offset that jumps
between two adjacent integers. Accepting such jitter is not allowed:
`startedAt` and `endedAt` are formatted at different moments, and on a short
session the end may come out before the start, and the server rejects such a
line. On Switch the same jitter led to a duplicated session.

A correction is accepted only if it differs from the **accepted** one by more
than a second. Drift is not lost: the difference accumulates until it crosses
the threshold, and is then taken in full.

## 0.5.0

The right profile and a clock correction.

- `account` is determined through vsh (`xusers()->GetCurrentUserNumber()`, the
  13th method in the table) and read from `/dev_hdd0/home/<id>/localusername`.
  Before, on a console with several profiles the name had to be set in the
  config, and all sessions went out under one person regardless of who played;
- the profile is remembered at the start of a session, not once at load: the
  user can be switched without rebooting the console;
- **clock correction from server time.** On CFW the RTC lies, and the server
  rejects timestamps from the future, while the client does not find out, since
  it does not read the response body. The time is taken from the standard `Date`
  header, present in any HTTP response: no JSON parser and no change to the
  server contract. The offset is computed on the first reply and applied to all
  timestamps;
- the first heartbeat goes out right after load, not after a minute, so that the
  correction appears before the first session closes.

## 0.4.1

Send diagnostics: the first three heartbeats show the response code as an XMB
notification (`gwm-stats hb: 200` or `err -3` and the like). Without this the
plugin silently ignored the result, and the cause of a failure could not be
seen.

## 0.4.0

Sending to the server per the contract `docs/ingest-api-v1-client.md`.

- `POST /ingest/v1/sessions`: a batch of closed sessions from the queue;
- `POST /ingest/v1/heartbeat` every 60 seconds, with an empty `current[]` when
  nobody is playing;
- `Authorization: Bearer` from `gwm.cfg`; without a token the plugin makes no
  network request at all;
- the queue was rebuilt: instead of a stream of `start`/`stop` events it holds
  ready objects of closed sessions, exactly as they go to the server;
- time is ISO 8601 from the RTC (the console clock returns UTC);
- `account` is determined from `/dev_hdd0/home/*/localusername` if the console
  has one profile; otherwise it comes from the config;
- a line is removed from the queue only after `200`. On `400` and `413` the
  batch is also discarded, as it will not become more valid and an endless retry
  would jam the queue; on `401`, `429`, `5xx` and network errors the queue is
  kept;
- the config is reread every 5 minutes until it is found: the token can be
  entered without rebooting the console.

Deliberately not implemented: `GET /ingest/v1/sync` and backfill by watermark,
which require parsing JSON in the response, while the source of truth for us is
the queue file on the HDD. Trophies (`/ingest/v1/trophies`) are the next
iteration.

## 0.3.0

Sessions and a queue on disk.

- a state change produces `start` / `stop` events with a duration;
- a `heartbeat` every 5 minutes, so that a session does not vanish if the console
  is switched off with the button: the server closes it by the last beacon;
- events are written to `/dev_hdd0/tmp/gwm/queue.jsonl` as line-by-line JSON,
  with growth capped at 512 KB;
- duration is computed as a difference of RTC ticks, not unix time: on CFW the
  clock is often off, while the tick is monotonic;
- event building is covered by host tests, including escaping of quotes in game
  titles and protection against buffer overflow.

Nothing is sent to the server yet.

## 0.2.0

Game detection. **The first version hangs: do not use.**

- detecting the running game through `game_plugin` / `gameInfo`;
- an XMB notification on a state change.

The first build of 0.2.0 hung the XMB on the very first poll: the thread was
created with a `0x2000` stack, as in `wm_vsh_menu`, but `gameInfo` goes deep into
`paf`. Fixed by switching to webMAN's `poll_thread` parameters: a 48 KB stack,
priority `0xA00`. Details are in the README.

## 0.1.0

A minimal loadable module, a check of the whole chain.

- PRX build (`ET_SCE_PPURELEXEC`), `scetool` signing, loading into vsh;
- an XMB notification through `vshtask` by NID.

The first build hung the XMB instantly: `module_start` returned a value without
ending itself through `_sys_ppu_thread_exit`. Details are in the README.
