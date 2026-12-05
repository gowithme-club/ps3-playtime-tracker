# gowithme.club for PS3

A VSH plugin for PS3 (CFW / PS3HEN) that detects the running game and sends
play statistics to [gowithme.club](https://gowithme.club/). No second device:
the plugin lives on the console itself and sends the data on its own.

The goal is a package the community can pass around: install the PKG, link the
console with a code, play.

**To install on your own console**, see the [README](../README.md#install):
three steps for anyone who just wants it working.
The rest of this file is how it is built, what was measured and what was
decided: material for whoever works on the plugin.

## Family of repositories

This plugin is one of the clients of the gowithme.club server. All domain logic
(dedup, sessions, trophies, live status, dashboard) lives on the server; the
client only sends events through the ingest API.

| Repository | Role |
| --- | --- |
| [server](https://github.com/gowithme-club/server) | the server and the ingest contract: `docs/ingest-api-v1.md`, and for client authors `docs/ingest-api-v1-client.md` |
| **ps3-playtime-tracker** (this repository) | client: VSH plugin for PS3 (CFW / PS3HEN) |
| [switch-playtime-tracker](https://github.com/gowithme-club/switch-playtime-tracker) | client: Atmosphere sysmodule for a modded Switch, same ingest |
| [ios-app](https://github.com/gowithme-club/ios-app) | iOS app: reads the server's public API, does not write to ingest |

Changes to server behaviour or to the contract itself go to server, not here.
The Switch client solves the same problems on another console: for questions
about ingest behaviour (dedup, watermark, body formats) it is worth comparing
with it.

## How it works

The PS3 cannot keep background homebrew processes: when a game starts, the XMB
unloads the application. Only a VSH plugin stays resident: an `.sprx` loaded
into the `vsh.self` process while the system boots (this is how webMAN MOD
works). That is why the product is a plugin.

```
vsh.self
 └── gowithme.club.sprx resident plugin
      ├── game detection      game_plugin → gameInfo, polled every 10 seconds
      ├── sessions            a closed session = startedAt + endedAt + seconds
      ├── trophies            the profile's TROPUSR.DAT, stat every cycle, parse on change
      ├── queue               /dev_hdd0/tmp/gowithme.club/queue.jsonl — survives offline and power-off
      ├── session snapshot    /dev_hdd0/tmp/gowithme.club/open.jsonl — the open session, every cycle
      └── sending             heartbeat once a minute + sessions when closed + trophies,
                              Authorization: Bearer from gowithme.club.cfg
```

The plugin deliberately does not depend on webMAN, IRISMAN or anything else: it
is self-contained and can sit next to them.

## Status

Requests as they appear in the server stub (`tools/mock_ingest.py`) that
implements the contract `docs/ingest-api-v1-client.md`:

```
POST /ingest/v1/heartbeat   every 60 seconds, exactly on schedule
  {"sentAt":"2026-08-16T21:45:45Z","current":[{"account":"SamplePlayer",
   "titleId":"BLES00951","titleName":"DRIVER San Francisco",
   "platform":"ps3","startedAt":"2026-08-16T21:43:55Z"}]}

POST /ingest/v1/sessions    10 seconds after leaving the game
  {"sessions":[{... "startedAt":"...21:43:55Z","endedAt":"...21:47:55Z",
   "seconds":240}]}

POST /ingest/v1/trophies    when TROPUSR.DAT changes, one pass at load
  {"account":"SamplePlayer","platform":"ps3","setId":"NPWR00331_00",
   "trophies":[{"id":1,"earnedAt":"2026-08-16T21:31:22Z"},
               {"id":26,"earnedAt":"2026-08-16T21:41:12Z"}, ...]}
```

`endedAt − startedAt` equals `seconds`: the RTC tick count and the timestamps
agree independently. The queue on disk is cleared after `200`.

The `account` field in all three requests is the console's local profile name,
and all three take it from the same place: an explicit value from
`gowithme.club.cfg` if set, otherwise the `localusername` of the profile whose
data is being sent. This matters: the dedup key on the server includes
`account`, so diverging names would produce two different people — sessions
under one, trophies under the other.

The plugin's state is written to `/dev_hdd0/tmp/gowithme.club/status.txt` as
"key = value" pairs and rewritten every cycle. Whether the plugin is running
and the console is linked is shown on the TV by the installer (section
"Installer").

## What goes to the server

Three of the four endpoints are implemented:

- `POST /ingest/v1/heartbeat` — every 60 seconds, with an empty `current[]`
  when nobody is playing, and with `system`: the firmware ("4.92") and the
  payload ("PS3HEN 3.5.0", "Cobra 8.4"), read at start with system calls 387
  and 8, as in vsh_menu from webMAN MOD (`plugin/system.h`); whatever could
  not be read is not sent.
  And with `consoleId`, an anonymous console identifier by which the server
  recognises the console when it connects again and returns the same device
  instead of creating a second one (`plugin/console_id.h`);
- `POST /ingest/v1/sessions` — a batch of closed sessions right after leaving
  a game, and retries until the server confirms;
- `POST /ingest/v1/trophies` — the full state of one trophy set.
  Every ten-second polling cycle the plugin runs `stat` on all of the
  profile's sets and compares the pair (size, `mtime`) with the one from the
  last parse. While nothing has changed, a pass costs no reads and no
  requests; a changed set is parsed and sent, one per cycle, because parsing
  everything at once would blind game detection for over a minute. An earned
  trophy goes out in about ten seconds.

  The marks live in memory, so after the plugin loads all sets are parsed
  again — this is the full pass that picks up trophies earned while the plugin
  was not running.

  The body has no `title` field: the plugin does not know which game a set
  belongs to, and the server enriches names through PSN by `setId`.

## What the server has right after installation

The first question people ask: will everything they played before installing
the plugin show up? The answer differs for trophies and for playtime.

**Trophies come through in full.** The earn time is stored in `TROPUSR.DAT`
itself, so a trophy earned a year ago goes out with last year's `earnedAt`.
The pass over all sets happens on every plugin load, so no special "first
install" mode is needed.

A year-long backlog does not spam Telegram, but not because of the `firstSeed`
flag in the reply — it only tells the client that the seeding was the first
one. Announcements are cut off by comparing times: only what has an
`earnedAt` newer than the moment the first set of that account arrived enters
the notification queue. A useful consequence: the order of sets and the pauses
between them change nothing, so there is no point in splitting the pass into
"one set first, the rest later".

**There will be no session history — there is nowhere to get it.** The PS3
keeps no playtime record; that appeared only on PS4:

| where it could be | what is actually there |
|---|---|
| `/dev_hdd0/vsh/` | `rtcalarm.dat`, `task.dat`, `pushlist` — nothing about games |
| `etc/boot_history.dat` | 32 bytes, one `titleId` of the last game, no time |
| `savedata/<TITLEID>/` | only the directory's mtime: "visited around then" |

Indirect sources (save mtimes, trophy times) give moments, not durations.
Invented durations are not added next to measured sessions: the dashboard
would stop telling data from guesses. Hours count from the day of
installation, the same way PSN shows trophies with their history while playtime
starts counting from the moment of connecting.

**Trophies are read only for the active profile.** On a console with several
profiles the plugin does not go into other people's directories. The walk takes
the current user at each step, so switching profile switches trophies too: over
time everyone who actually plays reaches the server, not everyone who ever
created a profile.

## How the client knows what is already delivered

`GET /ingest/v1/sync` and watermark backfill are **deliberately not
implemented**. Using them means parsing JSON from the reply and comparing
dates, that is, putting a parser in the plugin where today there is only a
string builder. There is no need: the source of truth is the queue file on the
HDD, a line is removed only after `200`, and the server is idempotent. A
watermark is for recovering after local state is lost, but if the file on disk
is gone there is nothing to recover. The client looks only at the HTTP code.
The reply body is read in one case — after sending sessions, for the game
total in the notification: if the batch held one session and the server
recorded it, `totalSeconds` is taken from the reply (`plugin/reply.h`). A
reply through Cloudflare is over a kilobyte of headers and the body arrives in
chunks; a number split by a chunk boundary is not taken, and the notification
then goes without "Total".

Handling of codes: `200` — the lines leave the queue; `400` and `413` — the
batch is dropped too, it will not become valid, and an endless retry would jam
the queue; `401`, `429`, `5xx` and network errors — the queue is kept until
the next attempt.

## A week without network

A console can easily sit for a month at a summer house with no internet, and
everything it collected must arrive intact. The queue on the HDD exists for
that, but one file is not enough: two things break in non-obvious ways offline.

**Time.** The clock correction arrives with the `Date` header, that is, only
with a server reply. Without a network there is nowhere to get it. So the queue
stores the **console's raw time**, and the correction is added at send time,
when it is known. The timestamp has a fixed width, so the shift is done right
in the buffer, without rebuilding the line or parsing JSON.

The difference is not cosmetic: on a console with a live battery it is about a
minute, but on a console with a dead CR2032 — a common PS3 ailment — the clock
resets on every power loss, and the whole catch would go out dated in the
2000s. The case "the clock jumped while the console sat without network"
cannot be cured: the console simply has no such information.

**The clock in the middle of a game.** Session length is the difference of two
readings of the console clock. If the clock was set back during the game, the
end comes before the start; the plugin closes such a session at the last
snapshot (see "Power-off in the middle of a game") rather than inventing a
length. Setting the clock forward is currently added to the session: the
server clamps it to 18 hours, but it would be better to measure with a counter
that does not depend on the clock setting.

**Fragments in the queue.** A power-off in the middle of an append leaves a
line without an end, and the next session lands right after it. Only the whole
session goes into the batch from such a line — everything from the last
`{"account":"`; the fragment is discarded (`gowithme_queue_line_session` in
`record.h`). The remainder of the queue after sending is moved through a
temporary file and takes its place only if moved in full; a temporary file left
after a power-off is put back in place at load.

**Queue growth.** The 512 KB ceiling is about two and a half thousand
sessions, that is, years of play. It can be reached only if sending is broken
for good. At the ceiling the queue stops accepting new lines instead of
dropping old ones: what has accumulated has already survived power-offs and
deserves delivery more than the next line.

## Power-off in the middle of a game

A session enters the queue when leaving the game for the XMB. But a console is
often switched off straight from a game, and then the plugin never sees the
transition: the session lived only in memory and was lost entirely. On the
server such evenings looked odd — trophies for the day, no playtime. The
server sees them only through live status, which goes out after five minutes of
silence, and it does not save a session from it: it does not know whether the
real one will come later.

The open session is written every polling cycle to
`/dev_hdd0/tmp/gowithme.club/open.jsonl` as a ready queue line, closed "now"
(`plugin/checkpoint.h`). A normal close deletes the file. If the file is there
when the plugin loads, the previous run ended in the middle of a game, and the
line goes into the queue with the end at the last snapshot. The loss is at most
ten seconds, and the length is still measured by the console, not invented.

**Time.** Unlike the queue, the snapshot always survives a reboot. On a console
with a dead CR2032 the clock resets, and the raw timestamps of the previous run
have nothing to do with the new run's correction. So the snapshot is written
with corrected time (first byte `c`) if the correction was learned in that run,
otherwise raw (`r`). Recovery runs after the first heartbeat and converts the
corrected line to the new run's raw time — sending adds the correction back,
and exactly the timestamps from the snapshot reach the server. If the network
has not come up yet in the new run, the line is put as is, and the error equals
the difference of the corrections — seconds on a live clock.

**Interrupted write.** The snapshot is written through a temporary file;
recovery reads the temporary one if the main one is missing or broken, and
discards a line with no closing brace and newline. The snapshot is deleted
after the session is written to the queue, not before: power lost between the
two gives the line twice with the same `startedAt`, and the server drops such
a duplicate by a unique index.

Unloading the plugin in the middle of a game (`unloadprx`) also leaves the
snapshot: at the next load the session closes at the last snapshot, and if the
game is still running, a new one starts.

## Signing

The plugin is signed with `scetool` using the same parameters webMAN uses for
its vsh plugins (key revision `0A`, auth-id `1070000052000001`).

The ready-made `scetool.exe` from the webMAN repository does not work: it is
built for Cygwin and needs `cygwin1.dll` and `cygz.dll`, which are not there.
So `scripts/get-signing-tools.sh` builds scetool from source — it is
self-contained (its own aes, sha1, ec, ecdsa), and the only external
dependency is zlib. It builds natively on macOS arm64, so signing is fast and
needs no wine:

```bash
make signing-tools
```

The keys and curves come from webMAN and live in `vendor/`, which is in
`.gitignore`: there is no point in making another public copy of console keys.

So the build is split: compilation in a virtual machine (the SDK's win32
compiler is needed), signing on the host.

## Build

### Why PSL1GHT is not enough

Checked against an installed ps3dev toolchain, not against documentation:

| needed for a PRX | in ps3dev |
|---|---|
| `ppu-gcc -mprx` | no, `unrecognized command line option` |
| PRX startup files `ecrti.o` / `ecrtn.o` | no |
| `ppu-lv2-prx-exportpickup` | no |
| vsh/paf export stubs | no |
| the `ET_SCE_PPURELEXEC` format in binutils | no, only `elf64-powerpc` |

PSL1GHT's `sprxlinker` does not save the situation — despite the name, it does
not produce a PRX module. By its source: it takes a finished homebrew ELF, sets
`e_ident[EI_OSABI] = ELFOSABI_CELLLV2`, requires a `.sys_proc_prx_param`
section, and fixes the import counters in `.lib.stub` and the `.opd` records.
That is the side of a *consumer* of system PRXs, not the module side.

The `binutils-2.22-PS3.patch` patch from ps3toolchain adds nothing either: 90
lines, touching only the linker's SPU emulation, with no `prx`/`SCE` in it.

The layout in webMAN itself confirms the boundary — of its 18 subprojects
PSL1GHT builds only ordinary applications (`reloadxmb`, `load_wmm`,
`pkglaunch`, `prepISO`, `updater`), while everything resident (`vsh_menu`,
`wm_proxy`, `ps3mon`, `slaunch`, `video_rec`) and the lv2 payloads (`netiso`,
`rawseciso`) are Cell SDK only.

So the plugin is built with the Cell SDK, attached through `CELL_SDK`. The
installer is built with it too: an ordinary PSL1GHT program does not start on
PS3HEN (section "Installer").

The Cell SDK is needed **only on the build machine**: the code is not linked
against proprietary libraries, vsh functions are resolved at runtime by NID
(see below), and the binary pulls in no dependency.

### Cell SDK

It is not part of the repository and cannot be. From the offline installer
4.75 three packages from `InstallFiles` are needed; the other ~7 GB is
documentation, devkit updaters and samples:

| package | what is needed from it |
|---|---|
| `PS3_Toolchain_411-Win_420_001.zip` | `ppu-lv2-gcc` 4.1.1, `ppu-lv2-ld`, `ecrti.o`/`ecrtn.o` |
| `PS3_SDK-475_001.zip` | `cell/target` — headers and libraries; `cell/host-win32/bin` — `ppu-lv2-prx-libgen`, `ppu-lv2-prx-strip`, `make_fself` |
| `PS3_SDK_Samples-475_001.zip` | `cell/samples/mk/*` — the build system |

```bash
unzip -q PS3_Toolchain_411-Win_420_001.zip -d sdk
unzip -q PS3_SDK-475_001.zip              -d sdk 'cell/target/*' 'cell/host-win32/*'
unzip -q PS3_SDK_Samples-475_001.zip      -d sdk 'cell/samples/mk/*'
```

This gives ~350 MB in `sdk/cell`; the `sdk/` directory is in `.gitignore`, and
the installer itself can go there too. Without the second package the build
fails twice: first on the missing `sys/prx.h`, then on `ppu-lv2-prx-libgen`.

### Build host: a real x86 is needed

The SDK's host binaries exist only for win32 (`PE32 i386`); the installer has
no Linux or macOS builds, though the build system provides for them
(`sdk.makedef.mk` picks `host-linux` by `uname`).

`ppu-lv2-gcc.exe` has its relocations stripped, so it must load exactly at
`ImageBase=0x400000`. **This does not work under user-mode emulation**: Rosetta
and qemu-user live in the same address space as the program and occupy that
address, and wine fails with `STATUS_CONFLICTING_ADDRESSES` (`c0000018`).
Tried and closed:

| approach | result |
|---|---|
| amd64 container, wine64 | no `syswow64/ntdll.dll` — a 32-bit PE does not start |
| amd64 container + `wine32:i386` | libraries in place, still `c0000018` |
| i386 container (`linux/386`) | `c0000018` |
| `WINEPRELOADRESERVE`, `setarch -R`, `WINEARCH=win32` | do not help |

**A full virtual machine solves it.** In an x86_64 VM the guest kernel manages
the address space itself, there is no collision, and everything builds on Apple
Silicon:

```bash
brew install colima qemu lima-additional-guestagents
make vm     # bring up the environment (the first run is slow: it is emulation)
make sprx   # build the plugin
```

`scripts/vm-setup.sh` installs wine into the VM and prepares the SDK. Two
non-obvious details without which the build fails:

- **path case.** Wine returns paths in lower case (`z:/users/...`), while
  Linux is case-sensitive — the compiler cannot find even its own `stddef.h`.
  Fixed with a link `/users -> /Users`.
- **WINEPATH.** `ppu-lv2-gcc` looks for its tools (`ppu-lv2-prx-libgen` and the
  rest) through the Windows `PATH` inside wine, not the host's `PATH`.

On a real x86_64 Linux the VM is not needed — `docker/Dockerfile.cellsdk` and
`make sdk-image` are enough.

The build is not moved to public CI: the SDK is proprietary and cannot be put
into GitHub Actions. The maintainer builds release PKGs locally and the
community gets the finished file.

### Linking quirks

Building from the offline installer does not work "like webMAN" — some Sony
tools are not in it:

- the default gcc specs call `--alternative-ld=ps3ppuld`, the SN Systems linker
  from ProDG. It is in none of the installer's packages, `SNCPPUToolchain`
  included. The `-mno-sn-ld` flag switches to the GNU linker `ppu-lv2-ld`,
  which is there;
- `--strip-unused-data` from the webMAN makefile is an option of the same SN
  linker, and the GNU linker does not know it. We do without it, at the cost of
  a slightly larger size.

### vsh stubs and licence

`libvsh_export_stub.a`, `libpaf_export_stub.a`, `libvshmain_export_stub.a` and
the others are **not from Sony's SDK**; they are not there at all. They are the
scene's work and live in the webMAN MOD repository, in `lib/`. `scetool` and
the signing keys come from there too.

The consequence: webMAN MOD is distributed under **GPLv3**, so this project is
GPLv3 as well. For a plugin meant for the community this is fine, but there is
no choice here: both the stubs and the NID-resolving technique come from there.

## Module skeleton

A vsh plugin's `module_start` runs **as a thread** inside vsh and must end
itself explicitly. If it simply returns a value, the XMB hangs dead, instantly,
while the module is still loading. The sign: webMAN and FTP do not respond,
ping works, and only a power-off helps.

The right way (literally as in `wm_vsh_menu`):

```c
int gowithme_start(uint64_t arg)
{
    sys_ppu_thread_create(&tid, thread, arg, -0x1d8, 0x2000, 1, "name");
    _sys_ppu_thread_exit(0);      // without this line the console hangs
    return SYS_PRX_RESIDENT;
}
```

From the same family, all mandatory:

- the start signature is `(uint64_t arg)`, not `(size_t, void *)`;
- `_sys_ppu_thread_exit` is a direct syscall 41, not in the SDK headers;
- stop does its work in a separate thread, joins it, then
  `finalize_module()` (syscall 482) and again `_sys_ppu_thread_exit(0)`.

### Worker thread stack

Another hang is on the very first `gameInfo` call. The cause is the stack size:
the thread was created with `0x2000` (8 KB), as in `vsh_menu`. But that thread
draws an overlay, whereas `View_Find` → `plugin_GetInterface` → `gameInfo` goes
deep into `paf`. For the same call webMAN gives its `poll_thread` **48 KB**
(`THREAD_STACK_SIZE_POLL_THREAD`) and priority `0xA00` (`THREAD_PRIO_POLL`).

The symptom is characteristic: a build that only shows a notification works
(`vshtask_notify` is a small call), while a build with detection kills the XMB
instantly. If a plugin hangs where it starts touching vsh interfaces, look at
the stack, not the logic.

The rule of thumb: take thread parameters from the webMAN function that does
the same thing, not from the first plugin that comes to hand.

## How the plugin gets the game name

The reference is webMAN. Two independent paths, both without linking against
Sony stubs:

1. **Through vsh (primary).** `getNIDfunc` walks the vsh export table from
   `*(u32*)0x1008C + 0x984`, finds `View_Find` and `plugin_GetInterface` in the
   `paf` module (NID `0xF21655F3` and `0x23AFB290`), then
   `View_Find("game_plugin")` → `gameInfo(buf)`, where `buf+0x04` is the Title
   ID and `buf+0x14` the name.
2. **Through syscall 8 (fallback).** The PS3MAPI opcode `0x7777`, commands
   `0x0021` (`GET_ALL_PROC_PID`) and `0x0022` (`GET_PROC_NAME_BY_PID`) give the
   pid and the EBOOT path, from which the Title ID is extracted; the name comes
   from `PARAM.SFO`. Needs Cobra/Mamba/HEN.

Path 1 gives both the ID and a human-readable name at once, so it is primary,
and path 2 is a fallback if the `game_plugin` interface is unavailable.

## What the plugin says in the XMB

Notifications go into the system toast in the top right corner —
`vshtask_notify` (NID `0xA02D46E7`), the same call webMAN introduces itself
with at boot. Messages are two or three short lines: who is speaking or which
game it is about, what happened, how it ended. The language is the console's
system language, English where we have no translation; the wording is shared
with the PS5 and Switch clients.

How the toast behaves:

- **`\n` breaks the line** — the box grows in height to fit the content;
- **a line wraps by itself at 28 characters**, at a space if there is one and
  through a word if not. The two-line webMAN splash at boot is the same
  layout, not its own wrapping;
- **no truncation** at least up to a hundred characters: such a line fits into
  four lines. Cutting the game name, as PS3PlaytimeTracker does (40
  characters), is not required.

Hence the layout: the lines are broken by the plugin itself and each, except
the game name, is no longer than 27 characters (`GOWITHME_TOAST_COLS`) —
otherwise the toast would wrap it itself, tearing the "h" off the number. A
test guards the length in every language, counting a Japanese, Chinese or
Korean character as two: how wide the toast is for them is not known, and two
is the safe side.

To check the format without spending a reboot on every try, take a screenshot
through webMAN. webMAN has no command of its own for showing arbitrary text:
`notify.ps3` draws its own "notify.ps3 : OK" and ignores the message from the
request.

```
gowithme.club started            the plugin loaded: version and the
1.1.0 · SamplePlayer             profile it sees

gowithme.club has no token       loaded, but nothing to send with
Add gowithme.club.cfg

gowithme.club not connected      the first request to the server failed;
Token rejected (401)             a successful one is not shown

gowithme.club isn't running      a plugin before 1.1.0 is in memory:
Delete the old gwm.sprx,         the new one does not work next to it
restart the console
and load the plugin again

Demon's Souls                    the session is closed and recorded; "total" is
47 min recorded                  the game total from the server's reply
12 h total

Demon's Souls                    the session waits in the queue
47 min, will send later
No connection (-3)

gowithme.club                    a trophy set was sent
Trophies sent
```

In other languages the same lines come from `plugin/messages.h`.

The reason is printed as a word and a number together — `Token rejected (401)`,
`No connection (-3)`: the word is for a person at the TV, the number is for
when they bring it to support. The transport's own codes take the whole range
-1..-6 (`http.h`), so they translate without remainder; of the server's replies
those are named where the number explains nothing by itself.

The plugin says "recorded" not by the `200` code but by the reply: the server
accepts and rejects lines one by one, answering `200` all the same. If it did
not take the batch's only session, the toast says "not recorded / Refused by
the server", and about a utility the server does not count as a game (a
homebrew store) it says nothing at all (`plugin/reply.h`).

The difference between "will send later" and "not recorded" is not cosmetic:
`400` and `413` clear the queue (see `upload.h`), so the data is nowhere any
more, while everything else stayed on disk and will go later.

**The session message is shown not at once but on the next polling cycle**, plus
a second. Showing it at the moment the session closes loses the race against
the black game→XMB transition screen: the toast goes into it and vanishes
unnoticed. PS3PlaytimeTracker does the same: the notification is put in a
buffer and fires a cycle later.

Three things deliberately absent:

- **notifications for every earned trophy.** The XMB shows its own popup, and
  ours would duplicate it over gameplay. Besides, we have nothing to say:
  `TROPUSR.DAT` has no trophy names, only numeric ids, and which game a set
  belongs to is known only to the server, so `setId` does not go into the
  notification;
- **messages until the end of the first trophy pass.** The `trophy_cache` marks
  live in memory, and after every load the plugin sends all sets again, one per
  cycle. With four dozen sets that is a popup every ten seconds for about seven
  minutes, and none of them about a fresh trophy. Notifications turn on when a
  pass goes by idle: after that, sending a set means it changed;
- **repeats of one refusal.** An unmarked set is retried once a minute, and with
  an expired token the popup would appear for the whole play session. The first
  refusal in a series is shown, then silence until success.

The texts are built in `plugin/msg.h` separately from vsh and checked by
`tests/msg_test.c`: a person reads the message at the TV, and checking the
format on the console costs a reboot.

### Languages

The PS3 offers nineteen languages, and both the notifications and the
installer speak each of them. The words are two generated tables, one line per
language: `plugin/messages.h` and `installer/app/texts.h`. A message is built
from templates — "%s recorded", "Записано %s" — so word order belongs to the
translation; vsh has no `snprintf`, so the plugin fills its `%s` itself
(`gowithme_fmt`). `tests/lang_test.c` checks that every translation keeps
English's conversions in the same order and the same line breaks, and that the
longest filled-in string fits the installer's buffers.

The PS3 numbers its languages twice (`plugin/lang.h`). A game, the installer
among them, reads `cellSysutilGetSystemParamInt(CELL_SYSUTIL_SYSTEMPARAM_ID_LANG)`:
0 Japanese, 1 English (US), 2 French … 8 Russian … 18 English (UK), 19 Turkish.
The plugin lives inside vsh and reads xRegistry through
`xsetting_0AF1F161()->GetSystemLanguage`, where the first nine come in another
order: 0 German, 1 English, 2 Spanish, 3 French, 4 Italian, 5 Dutch,
6 Portuguese, 7 Russian, 8 Japanese, and from 9 on as in cellSysutil. The
series is webMAN MOD's (`include/init/language.h`). Any other code is English.
`status.txt` shows the setting's value and the language chosen:
`language = 7 ru`.

The firmware's fonts decide what the installer can draw. `SCE-PS3-RD-*-LATIN2`
is `LATIN` with Polish and Turkish added, so the installer sets everything in
it. Japanese, Korean and Chinese come from their own font underneath, loaded
only on a console in that language: `NR-*-JPN`, `YG-*-KOR` (Hangul only) and
`DH-R-CGB` for both Chinese scripts, which has no bold. A character no font
has is drawn as "?". Japanese and Chinese carry U+200B, the zero-width space,
between phrases: no firmware font has it, so the canvas never draws it and
breaks a line there. The toasts are drawn by the XMB, so the notifications
carry no U+200B.

## Autostart: the plugin registers itself

The line in `/dev_hdd0/autoexec.bat` was the one installation step where a
person had to edit a system file by hand — with Windows line endings and an
eye on other plugins already living there. The plugin runs inside vsh and can
reach this file itself, so it appends itself there (`plugin/autostart.h`).

Three rules, from which everything else follows:

- **register only after confirmed operation** — after the first `200` reply
  from the server. By then it is proven that the plugin is up, the token is
  right and the network is there. Registering earlier would load, on every
  console boot, a module about which nothing is known — and which in the worst
  case drops the XMB;
- **leave other people's content alone.** Our own line is appended to the end,
  after the existing ones, not instead of them. If our line is already there,
  nothing is done, however many times the plugin restarts. A line commented out
  by hand is also considered ours and is not resurrected: the person removed it
  deliberately;
- **what we do not understand we do not touch.** A file that did not fit the
  buffer whole is not rewritten at all: better to not register and leave it to
  the person than to cut someone else's autostart at the buffer boundary.

If the file has no `wait xmb` yet, a full block with the wait is written:
without it the command may run before the XMB is ready, and loading a plugin
early crashes the console. If the wait is already there, only `wait 3` is added,
so that two loads do not run back to back. The write goes through a temporary
file with a rename, as in `queue.h`.

Building the new content is separated from the file operations and checked by
`tests/autostart_test.c`: the file is not ours, and a mistake would cost the
person their whole autostart — that cannot be checked on a live console for the
first time.

**`autoexec.bat`, not `boot_plugins.txt`.** `boot_plugins.txt` loads the plugin
before the XMB appears, and a plugin that stumbles keeps the console from
coming up at all, whereas from `autoexec.bat` a failed load costs a reboot.

The installer appends the line right after linking: by then the server has
accepted the console, and the plugin is started in front of the person.

For whoever does not want this — `autostart = false` in `gowithme.club.cfg`;
the installer does not read this key and appends the line on linking anyway.
It is also needed for rollback: if a plugin once dropped the XMB and the line
from `autoexec.bat` was removed by hand, without this key the next manual load
would write it back.

## Installer

The player installs `gowithme.club_v<version>.pkg` and opens it in the Game section. It is
an ordinary program (`installer/app`, title id `GOWITHME0`), not a plugin: it
runs while open and cannot hang the XMB. In order (`start` in
`installer/app/main.c`):

1. A plugin before 1.1.0, if running, is stopped and its installation moves
   over (`legacy_stop`, `legacy_adopt`, `plugin/migrate.h`): the config, the
   queue, the open-session snapshot, the line in `autoexec.bat`. `gwm.sprx` is
   deleted.
2. `gowithme.club.sprx` is copied from the program's directory to
   `/dev_hdd0/plugins` through a temporary file; the same file byte for byte is
   not rewritten. A running plugin of the previous version is stopped before
   the file is replaced and is started again as the new one.
3. Without a key in the config the program asks the server for a code
   (`POST /ingest/v1/pair` with the console name, `consoleId`, firmware and
   payload), shows it with a QR code to `gowithme.club/ps3?code=…` and polls
   `/ingest/v1/pair/poll` at the interval from the server's reply until the
   person confirms the code on the site. After ten minutes the code changes.
4. Having received the key, the program writes it to `gowithme.club.cfg` as a
   `token` line, leaving the other lines alone, appends the line to
   `autoexec.bat` and starts the plugin. The plugin rereads the config on every
   polling cycle, so an already running plugin picks up the new key too.

**Starting without a reboot** goes through the Cobra and PS3HEN plugin loader,
system call 8 (`installer/app/loader.c`): `0x1EE7` loads a PRX into a free slot,
`0x364F` unloads what is in a slot, and PS3MAPI reports (`0x7777`, `0x0047`).
Slots are taken from the first: webMAN does not see slot zero, and unloading by
name would not have found the plugin there. Where there is no loader (RPCS3),
the plugin starts after a reboot, and the installer says so.

**Removal** takes our line out of `autoexec.bat`, along with the waits we put
before it (`gowithme_autostart_strip`, checked by `tests/autostart_test.c`); a
file left with nothing but waits is deleted. Then the plugin, the config, the
profile link and `/dev_hdd0/tmp/gowithme.club`. A running plugin works until
the reboot.

### Why the Cell SDK

A program built with PSL1GHT does not reach `main()` on PS3HEN 3.5.0 or in
RPCS3; the cause is not found. A program built with the Cell SDK from our own
package starts, so the installer is built with the same SDK in the same VM as
the plugin (`installer/app/Makefile`).

Signing is in `installer/build.sh`: NPDRM SELF, key revision 04, no program
sections in the signature (`--skip-sections`), control and capability flags as
in PSL1GHT's `make_self_npdrm`. PARAM.SFO and the package are built by
`installer/tools/sfo.py` and `installer/tools/pkg.py`; after the build the
script decrypts the signature back and compares the program (`elf_same.py`),
parses the package and compares the files. The XMB background, `PIC1.PNG`, is
drawn by `installer/tools/pic1.js`.

Screens are drawn straight into the frame buffer (`canvas.c`, `screens.c`) with
the firmware's system fonts from `dev_flash/data/font`. On a computer they are
drawn by `make preview FONTS=<directory>`: PPM snapshots in Russian and English,
or in the languages named by `LANGS="ja zh-Hans"`.

### Manual loading while debugging

A new plugin build is checked without the installer and without autostart: the
file and a config with a key in `/dev_hdd0/plugins/`, then, on a settled XMB,
`http://<console-ip>/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx`.
Next to a running plugin before 1.1.0 the new one touches nothing and shows
"gowithme.club isn't running / Delete the old gwm.sprx…": both would record
every session, and on the server it would double.

The fields of `gowithme.club.cfg` — only `token` is required, the rest override
the defaults from `config.h`:

| Field | Default | When to touch |
|---|---|---|
| `token` | none | written by the installer; without it the plugin makes no requests |
| `popups` | `true` | `false` — the plugin works silently, no notifications in the XMB |
| `autostart` | `true` | `false` — the plugin does not append itself to `autoexec.bat` |
| `host` | `gowithme.club` | your own server or the `tools/mock_ingest.py` stub; the installer uses the same |
| `port` | `80` | together with `host` |
| `account` | the current profile's name | when the name on the server must differ from the local one |

## Privacy

The plugin sends only what statistics need: the title id and name of the game,
the start, end and length of the session, earned trophies with their time, the
console profile name, the firmware, payload and plugin versions, and an
anonymous console identifier. The identifier is the first sixteen bytes of
SHA-256 of the PSID with a constant prefix (`plugin/console_id.h`): the PSID
itself never leaves the console, and the plugin does not read the IDPS. The
token goes in the `Authorization` header over plain HTTP — there is no TLS
stack on the PS3. Without a token in the config the plugin sends nothing. Until
linking, the installer sends only the code request: the platform, the console
name from the system settings, the same anonymous identifier, the firmware and
the payload.

The ingest protocol is described on the server side —
`docs/ingest-api-v1-client.md`
in the server repository. Here, the section "What goes to the server" records
only what is implemented on the client and why.
