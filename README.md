<p align="center">
  <a href="https://gowithme.club"><img src=".github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: your whole gaming history in one profile, from jailbroken PS5, PS3 and Switch consoles and official PlayStation, Steam, Xbox and Nintendo accounts" width="100%"></a>
</p>

<p align="center">
  <b>English</b> ·
  <a href="docs/readme/README.ru.md" lang="ru">Русский</a> ·
  <a href="docs/readme/README.ja.md" lang="ja">日本語</a> ·
  <a href="docs/readme/README.fr.md" lang="fr">Français</a> ·
  <a href="docs/readme/README.es.md" lang="es">Español</a> ·
  <a href="docs/readme/README.de.md" lang="de">Deutsch</a> ·
  <a href="docs/readme/README.it.md" lang="it">Italiano</a> ·
  <a href="docs/readme/README.nl.md" lang="nl">Nederlands</a> ·
  <a href="docs/readme/README.pt.md" lang="pt">Português (Portugal)</a> ·
  <a href="docs/readme/README.ko.md" lang="ko">한국어</a> ·
  <a href="docs/readme/README.zh-Hant.md" lang="zh-Hant">繁體中文</a> ·
  <a href="docs/readme/README.zh-Hans.md" lang="zh-Hans">简体中文</a> ·
  <a href="docs/readme/README.fi.md" lang="fi">Suomi</a> ·
  <a href="docs/readme/README.sv.md" lang="sv">Svenska</a> ·
  <a href="docs/readme/README.da.md" lang="da">Dansk</a> ·
  <a href="docs/readme/README.nb.md" lang="nb">Norsk</a> ·
  <a href="docs/readme/README.pl.md" lang="pl">Polski</a> ·
  <a href="docs/readme/README.pt-BR.md" lang="pt-BR">Português (Brasil)</a> ·
  <a href="docs/readme/README.tr.md" lang="tr">Türkçe</a> ·
  <a href="docs/readme/README.cs.md" lang="cs">Čeština</a> ·
  <a href="docs/readme/README.hu.md" lang="hu">Magyar</a> ·
  <a href="docs/readme/README.el.md" lang="el">Ελληνικά</a> ·
  <a href="docs/readme/README.ro.md" lang="ro">Română</a> ·
  <a href="docs/readme/README.th.md" lang="th">ไทย</a> ·
  <a href="docs/readme/README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="docs/readme/README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="docs/readme/README.uk.md" lang="uk">Українська</a> ·
  <a href="docs/readme/README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 on HEN or CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="LICENSE"><img alt="MIT license" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

An open-source homebrew playtime tracker for a PS3 with PS3HEN or custom
firmware. It records play time, play sessions, hours played and trophies and
syncs them to your [gowithme.club](https://gowithme.club) profile. No PSN
account needed. One installer package sets it up and links the console by a QR
code.

**Requires:** a PS3 on CFW, or on HFW with PS3HEN, with webMAN installed, and a free gowithme.club account.<br>
**Tested on:** 4.86–4.93 HFW with PS3HEN 3.0.3–3.6.0, CFW with Cobra 8.2–8.5.

<p align="center">
  <img src=".github/assets/profile.png" alt="A gowithme.club profile showing its PS3 games: 128 hours of playtime and the hours played in each game" width="100%">
</p>

## Features

- Every play session with its start, end and length, for disc, HDD and PSN games.
- Trophies read from the profile on the console, without PSN.
- Live “playing now” status on your profile; the XMB shows how long you played.
- Reports queue on the HDD and survive being offline or powered off; a session cut short by switching the console off mid-game is kept.
- Starts with the console and runs in the background.
- Notifications and the installer in 19 languages, following the console's.

<p align="center">
  <img src=".github/assets/profile-stats.png" alt="The same profile's statistics for PS3: hours, games, trophies and platinums, an activity calendar, records and hours by month" width="100%">
</p>

## Install

1. Download `gowithme.club_v<version>.pkg` from the
   [latest release](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   and install it with **Package Manager** in the Game column, from the root of
   a USB stick or from `/dev_hdd0/packages`.
2. Open **gowithme.club** in the Network column and choose **Link this PS3**. The
   installer sets up the plugin and shows a six-digit code with a QR code.
3. Scan the QR code with your phone, or enter the code at
   [gowithme.club/ps3](https://gowithme.club/ps3). Sign in with Google,
   Telegram or Discord; a new account is created on first sign-in. The plugin
   starts right away, without a reboot.

<p align="center">
  <img src=".github/assets/installer-pairing.png" alt="The installer on the console: Link this console, a six-digit code and a QR code" width="49%">
  <img src=".github/assets/installer-linked.png" alt="The installer after linking: Console linked and a QR code of the profile" width="49%">
</p>

No FTP and no config file to write. To update, open **gowithme.club** and choose
**Update** when it offers a new version; no reboot is needed. A version before
1.3.0 is updated by hand: install the new `gowithme.club_v<version>.pkg` over
the old one and open it. Settings and unsent sessions are kept. More help:
[docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

## FAQ

**How do I track playtime on a PS3 with HEN or CFW?**
Install `gowithme.club_v<version>.pkg`, open it and link the console with the code it
shows. Sessions, hours and trophies then show up on your profile.

**Do I need a PSN account?**
No. Trophies are read from the profile on the console.

**Does it sync trophies to PSN?**
No. It reads trophies from the profile on the console and sends them to
gowithme.club, not to PSN.

**Does it work with PS3HEN?**
Yes. It was tested on 4.86–4.93 HFW with PS3HEN 3.0.3–3.6.0. CFW works the same way.

**Does it start by itself?**
Yes. Linking adds the plugin to `/dev_hdd0/autoexec.bat`, which webMAN runs at
boot; other lines in that file stay as they are. On HEN the plugin starts once
HEN is enabled.

**Was it set up? Is it running?**
Open **gowithme.club** in the Network column again: it says whether the plugin
runs and whether the console is linked.

**Several people share one PS3. Is that a problem?**
No. Each console profile is linked separately and gets its own stats: open
**gowithme.club** on that profile and enter its code at
[gowithme.club/ps3](https://gowithme.club/ps3).

**Does it work offline?**
Yes. Reports wait on the HDD and go out once the console is online.

**Can it count playtime from before it was installed?**
No. The PS3 keeps no playtime history, so only games played with the plugin
running are counted.

**What does it send?**
The game's title ID and name, when each session started and ended and how long
it lasted, unlocked trophies with their times, the console profile name, the
firmware, HEN or Cobra version, the plugin version, the console's name and an
anonymous console identifier, a hash of its PSID. The PSID itself is never
sent, and the IDPS is not read. Until the console is linked, nothing but the
request for a code is sent.

**How do I remove it?**
Open **gowithme.club**, press R1 for Settings, then choose
**Remove the tracker**. Its line leaves `autoexec.bat`; the rest of the file
stays. To unlink the console, disconnect it in your gowithme.club settings. If
the XMB does not start after a reboot, see
[docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

## Build from source

Both the plugin and the installer are built with Sony's Cell SDK 4.75: the
open PSL1GHT toolchain cannot build a PRX. The SDK is proprietary and not
included.

```bash
make test-host       # host tests, no console needed
make vm              # x86_64 VM with the Cell SDK from sdk/cell
make signing-tools   # scetool, built from source
make sprx            # the plugin
make pkg             # the installer with the plugin inside
```

## Other platforms

- **Jailbroken consoles:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Official accounts:** PlayStation · Steam · Xbox · Nintendo · Discord, on [gowithme.club](https://gowithme.club)

## Support

[Telegram support](https://t.me/gowithme_club_support) ·
[GitHub issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests are welcome.

## License

[MIT](LICENSE).

Unofficial homebrew, not affiliated with or endorsed by Sony Interactive
Entertainment. PlayStation and PS3 are trademarks of their respective owners.
