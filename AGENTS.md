# Repository Guidelines

Canonical instructions for any agent working in this repository. `CLAUDE.md` only points here.

## What this is

A resident VSH plugin for a jailbroken PS3 (CFW / PS3HEN): `gowithme.club.sprx` (built as `plugin/gowithme_club.sprx`), loaded into `vsh.self` at boot, which detects the running game and pushes play activity to the gowithme.club server. PS3 unloads homebrew applications when a game starts, so a plugin inside `vsh.self` is the only shape that can keep running — that constraint is the reason for most of what follows.

People install it through `installer/`: a PKG with an ordinary program (title id `GOWITHME0`) that copies the plugin into `/dev_hdd0/plugins`, starts it without a reboot through the Cobra/HEN loader (syscall 8), links the console with a six-digit code (`/ingest/v1/pair`), adds the `autoexec.bat` line, and later shows whether the plugin runs, links the console again or removes the plugin. An install from before 1.1.0 is stopped and moved over by the same program (`installer/app/loader.c`, `plugin/migrate.h`).

`plugin/version.h` (`GOWITHME_VERSION`) is the single place the version lives; the Makefile reads it from there and names signed builds `dist/gowithme.club_v<version>.sprx` and the installer `dist/gowithme.club_v<version>.pkg`; a release attaches only the installer, `gowithme.club_v<version>.pkg`, which is what the site's download button serves, and its notes carry a SHA-256 table with that one row. Bump it whenever on-console behaviour changes — rolling back costs a console reboot, which is why every working build is kept.

## Sibling repositories

This plugin is one client of a server that owns all the domain logic — dedup, sessions, trophies, live status, dashboard. A client only forwards events over the ingest API; anything that changes server behaviour or the contract itself belongs in the server, not here.

- [server](https://github.com/gowithme-club/server) — ingest endpoints, web dashboard, public read API. The contract is its [`docs/ingest-api-v1.md`](https://github.com/gowithme-club/server/blob/main/docs/ingest-api-v1.md), with a client-author version at [`docs/ingest-api-v1-client.md`](https://github.com/gowithme-club/server/blob/main/docs/ingest-api-v1-client.md).
- [switch-playtime-tracker](https://github.com/gowithme-club/switch-playtime-tracker) — Atmosphere sysmodule for a CFW Switch, a second client of the same ingest API. Same flows on a different console, so it is the place to compare how heartbeat, closed sessions and trophies are supposed to behave.
- [ios-app](https://github.com/gowithme-club/ios-app) — SwiftUI app that reads the server's public API; it never writes to ingest.

## Documents and language

`README.md` (English) and its translations, `docs/readme/README.<lang>.md` in the 27 other languages the PS5 offers, are the short public pages for people installing the plugin — keep them in step with each other and with the site's setup guide: a change to `README.md` goes into every translation, and every page carries the same switcher of all 28 languages under the banner. `docs/DEVELOPMENT.md` is where the reasoning lives — what was measured on the console, what was rejected and why. Read the relevant section before changing behaviour it describes, and update it in the same commit. `CHANGELOG.md` records what changed in each version, not how it was tested; `docs/TROUBLESHOOTING.md` explains what a player sees when something fails. Everything here is in English: documents, the changelog, code comments, tool and test output, commit messages. Other languages appear only in the README's translations; the strings a player reads on the console speak the console's language, in every language the PS3 offers, English where it reports one we lack: the notifications (`plugin/messages.h`) and the installer's screens (`installer/app/texts.h`). Both tables are generated, one line per language; a new string goes into every language at once, and `make test` checks each translation's conversions, line breaks, toast width and buffers (owner decisions, 2026-12-04 and 2026-12-05).

## Build

Both the plugin and the installer are built with the **Cell SDK** (proprietary, expected at `sdk/cell`, which git ignores). PSL1GHT cannot produce a PRX at all: no `-mprx`, no `ecrti.o`/`ecrtn.o`, no vsh export stubs. The table in `docs/DEVELOPMENT.md` settles this; do not re-open it. A PSL1GHT program does not reach `main()` on PS3HEN either, while a Cell SDK one signed the way `installer/build.sh` signs it starts, so the installer stays on the SDK too.

The SDK's host binaries exist only as win32 PE32 executables with relocations stripped, so they must load at `ImageBase=0x400000`. Under user-mode emulation (Rosetta, qemu-user) that address is taken and wine dies with `c0000018`. A real x86_64 VM is the fix:

```bash
make vm      # colima x86_64 VM with wine + SDK (first run is slow)
make signing-tools   # scetool built from source into vendor/
make sprx    # compile in the VM, sign on the host, copy to dist/
make pkg     # sprx, then the installer around it: installer/build.sh
make preview FONTS=<dev_flash/data/font>   # the installer's screens as PPM, no console
```

`installer/build.sh` also refuses to package a program or plugin that carries paths from the build machine, the user name, an IP address or the old `gwm` name outside the migration paths.

`vendor/` holds scetool and console keys pulled by script and is gitignored — never commit it. There is no CI and there cannot be one: the SDK is proprietary. Release PKGs are built by the maintainer.

## Tests

`make test` (or `make test-host`) compiles `tests/*.c` with plain `cc` and runs them on the workstation — game detect, record and batch building, HTTP, clock, trophy parsing, trophy cache, offline time, XMB message texts and their line widths in every language, both maps from the system language code and every translation of the notifications and the installer's screens, `gowithme.club.cfg` parsing and which re-read replaces the config in use, autostart line building and removal, open-session snapshot parsing, firmware and payload names, the game total in the server's reply, the anonymous console identifier and the SHA-256 under it. This is the only check that exists without a console, so when a bug is reproducible in pure logic, add a host test for it instead of spending a console run.

`tools/mock_ingest.py` is a stub server implementing the client contract; it answers `200` and prints every request. Point `gowithme.club.cfg` at the workstation's IP and port to see exactly what the console sends.

## Verifying on the console

Verified hardware is 4.92 HFW with PS3HEN 3.5.0.

**Never put a new build into `boot_plugins.txt` first.** The plugin runs inside `vsh.self`, so a crash is a wedged XMB — and FTP is served by webMAN, which lives there too, leaving no way in. Load it temporarily through webMAN instead (`http://<console-ip>/loadprx.ps3?prx=/dev_hdd0/plugins/gowithme.club.sprx`, `unloadprx.ps3` to unload) on a settled XMB; the rollback is a power cycle.

The installer is an ordinary program and cannot hang the XMB. It runs in RPCS3, but RPCS3 implements neither syscall 8 nor 387, so starting the plugin and reading the firmware work only on a console; RPCS3's "Empty /dev_hdd0/tmp/" option wipes the plugin's queue at every boot.

What the plugin leaves on the console:

- `/dev_hdd0/tmp/gowithme.club/status.txt` — plugin state as `key = value` pairs, rewritten every cycle.
- `/dev_hdd0/tmp/gowithme.club/queue.jsonl` — the undelivered-events queue; it survives offline stretches and power-offs, and is cleared after a `200`.
- `/dev_hdd0/tmp/gowithme.club/open.jsonl` — the open session as a ready queue line, rewritten every cycle and removed on a normal close. Found at load, it means the console was switched off mid-game, and it goes to the queue ending at the last snapshot (`plugin/checkpoint.h`).
- `/dev_hdd0/tmp/gowithme.club/app.log` — the status app's own log (the app has no stdout and no debugger).
- `/dev_hdd0/plugins/gowithme.club.cfg` — token, optional explicit `account`, `popups`, `autostart`, host and port. Never commit a real token; the file is gitignored.
- `/dev_hdd0/autoexec.bat` — **not the plugin's file.** The installer appends the plugin's `loadprx` line when the console is linked, and the plugin itself does so after its first `200`; removal in the installer takes out that line and the waits it put before it (`plugin/autostart.h`). Other plugins live in that file: append, never replace, do nothing if the line is already there, and leave a file too large for the buffer alone. `autostart = false` opts out — and is what stops the line coming back when someone removed it by hand after a crash.

## Invariants that cost a console hang to learn

- `module_start` runs as a thread inside vsh and must end through `_sys_ppu_thread_exit`. Returning a value hangs the XMB. The frame follows `wm_vsh_menu` from webMAN MOD (GPLv3) deliberately, not stylistically.
- The poll thread gets a `0xC000` stack and `0xA00` priority, matching webMAN's `poll_thread`. `gameInfo` goes deep into paf; the 8 KB that suffices for a vsh_menu overlay hangs the console on the first poll.
- The `account` field must be identical in heartbeat, sessions and trophies — the server's dedup key includes it, so two spellings become two people. Explicit `account` from `gowithme.club.cfg` wins, otherwise `localusername` of the profile the data belongs to.
- Ingest is append-only and at-least-once; retries are free, deletions do not exist. `GET /ingest/v1/sync` and watermark backfill are deliberately not implemented — the on-disk queue plays that role. See the section in `docs/DEVELOPMENT.md` before adding them.
- Trophy sets are polled by `stat` on (size, `mtime`) each 10 s cycle, and at most one changed set is parsed per cycle: a full sweep at once blinds game detection for over a minute. Marks live in memory, so a plugin restart re-parses everything, which is how trophies earned while it was off get picked up.
- Session length is measured, never inferred. PS3 keeps no playtime history, and `docs/DEVELOPMENT.md` lists what was searched and found empty — do not backfill invented durations.

## Public texts

Strangers read everything here: the README pages, `CHANGELOG.md`, `docs/`, code comments and release notes. Before publishing a release or changing one of those texts, check it against these (owner decisions, 2026-12-03):

- No test reports: nothing about how or on what a version was checked — "Run on a console before release…", "Tested on … with …" in a changelog, "host tests pass, not yet run on a console". Proof of a check goes to the owner in the session, not into the text. The compatibility line in the README stays.
- Nothing of ours: no home network addresses (write `<console-ip>`), no names of our consoles or accounts, no firmware of our own console as "the test bench", none of our sessions with their dates.
- No project history: where the code used to live, which version was broken before, the diary of an investigation. A limit is stated as a fact, with its cause.
- README: the License section is the single line `[MIT](LICENSE).` and the trademark disclaimer; third-party notices stay where their licences require them (`LICENSE`, file headers). Features lists what a player gets, without small conveniences such as the new-version notice.

## Workflow

Commits land straight on `main`; the history has no merge commits.

## Brand

The product is **gowithme.club**: lowercase, never shortened to "gowithme"; `GWM` names only the friends' group. The descriptor, the slogan and how to write them live in the server repository, in [`src/public/brand.js`](https://github.com/gowithme-club/server/blob/main/src/public/brand.js) and [DESIGN.md, "Voice"](https://github.com/gowithme-club/server/blob/main/DESIGN.md#voice), with [the list of every text shown outside the site](https://github.com/gowithme-club/server/blob/main/DESIGN.md#copy-outside-the-site). Reuse that wording rather than writing a variant; when a text listed there changes here, update the list.

On the console everything is `gowithme.club` too: the plugin file, its config and folder, the notifications, the installer's XMB title and screens (`installer/build.sh`, `installer/app/screens.c`). Up to 1.0.x they were `gwm.sprx`, `gwm.cfg` and `/dev_hdd0/tmp/gwm`; `plugin/migrate.h` and the legacy line in `plugin/autostart.h` move an older install over, and go once no PS3 on the server reports a version below 1.1.0. `GWMSTATS0`, the title id of the status app removed in 1.1.0, stays only in `plugin/game.h`, which must not count that app as a game where it is still installed.
