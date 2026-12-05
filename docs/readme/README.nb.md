<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 playtime tracker. gowithme.club: hele spillhistorikken din i én profil, fra moddede PS5-, PS3- og Switch-konsoller og offisielle PlayStation-, Steam-, Xbox- og Nintendo-kontoer" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <a href="README.de.md" lang="de">Deutsch</a> ·
  <a href="README.it.md" lang="it">Italiano</a> ·
  <a href="README.nl.md" lang="nl">Nederlands</a> ·
  <a href="README.pt.md" lang="pt">Português (Portugal)</a> ·
  <a href="README.ko.md" lang="ko">한국어</a> ·
  <a href="README.zh-Hant.md" lang="zh-Hant">繁體中文</a> ·
  <a href="README.zh-Hans.md" lang="zh-Hans">简体中文</a> ·
  <a href="README.fi.md" lang="fi">Suomi</a> ·
  <a href="README.sv.md" lang="sv">Svenska</a> ·
  <a href="README.da.md" lang="da">Dansk</a> ·
  <b>Norsk</b> ·
  <a href="README.pl.md" lang="pl">Polski</a> ·
  <a href="README.pt-BR.md" lang="pt-BR">Português (Brasil)</a> ·
  <a href="README.tr.md" lang="tr">Türkçe</a> ·
  <a href="README.cs.md" lang="cs">Čeština</a> ·
  <a href="README.hu.md" lang="hu">Magyar</a> ·
  <a href="README.el.md" lang="el">Ελληνικά</a> ·
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Siste versjon" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 med HEN eller CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-lisens" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 playtime tracker

Homebrew med åpen kildekode som sporer spilletid på en PS3 med PS3HEN eller
custom firmware. Den registrerer spilletid, spilløkter, timer spilt og trofeer
og synkroniserer dem til profilen din på [gowithme.club](https://gowithme.club).
Ingen PSN-konto nødvendig. Én installasjonspakke setter alt opp og kobler til
konsollen med en QR-kode.

**Krever:** en PS3 med CFW, eller HFW med PS3HEN, der webMAN er installert, og en gratis konto på gowithme.club.<br>
**Testet på:** 4.92 HFW med PS3HEN 3.5.0.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="En profil på gowithme.club som viser PS3-spillene sine: 85 timer spilletid og timene spilt i hvert spill" width="100%">
</p>

## Funksjoner

- Hver spilløkt med start, slutt og varighet, for spill fra plate, harddisk og PSN.
- Trofeer lest fra profilen på konsollen, uten PSN.
- Sanntidsstatus «spiller nå» på profilen din; XMB viser hvor lenge du har spilt.
- Rapporter venter i kø på harddisken og går ikke tapt om konsollen er uten nett eller slått av; en økt som blir avbrutt fordi konsollen slås av midt i et spill, blir tatt vare på.
- Starter med konsollen og kjører i bakgrunnen.
- Varslene og installasjonsprogrammet finnes på 19 språk og følger språket på konsollen.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Statistikken for PS3 i samme profil: timer, spill, trofeer og platinatrofeer, en aktivitetskalender, rekorder og timer per måned" width="100%">
</p>

## Installering

1. Last ned `gowithme.club_v<version>.pkg` fra
   [siste versjon](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   og installer den med **Package Manager** i kolonnen Spill (Game), fra roten
   av en minnepinne eller fra `/dev_hdd0/packages`.
2. Åpne **gowithme.club** i kolonnen Spill (Game). Den installerer pluginen,
   starter den uten omstart og viser en sekssifret kode med en QR-kode.
3. Skann QR-koden med telefonen, eller skriv inn koden på
   [gowithme.club/ps3](https://gowithme.club/ps3). Logg inn med Google,
   Telegram eller Discord; en ny konto opprettes første gang du logger inn.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Installasjonsprogrammet på konsollen: «Link this console», en sekssifret kode og en QR-kode" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Installasjonsprogrammet etter tilkobling: «Console linked» og en QR-kode til profilen" width="49%">
</p>

Ingen FTP og ingen konfigurasjonsfil å skrive. For å oppdatere installerer du en
nyere `gowithme.club_v<version>.pkg` og åpner den; den erstatter pluginen uten omstart. En
installasjon fra før 1.1.0 flyttes over på samme måte, med innstillingene og
øktene som ikke er sendt ennå. Mer hjelp:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelsk).

## Ofte stilte spørsmål

**Hvordan sporer jeg spilletid på en PS3 med HEN eller CFW?**
Installer `gowithme.club_v<version>.pkg`, åpne den og koble til konsollen med koden den
viser. Økter, timer og trofeer dukker så opp på profilen din.

**Trenger jeg en PSN-konto?**
Nei. Trofeene leses fra profilen på konsollen.

**Synkroniserer den trofeer til PSN?**
Nei. Den leser trofeene fra profilen på konsollen og sender dem til
gowithme.club, ikke til PSN.

**Fungerer den med PS3HEN?**
Ja. Den er testet på 4.92 HFW med PS3HEN 3.5.0. CFW fungerer på samme måte.

**Starter den av seg selv?**
Ja. Ved tilkobling legges pluginen til i `/dev_hdd0/autoexec.bat`, som webMAN
kjører ved oppstart; andre linjer i filen blir som de er. Med HEN starter
pluginen så snart HEN er aktivert.

**Er den satt opp? Kjører den?**
Åpne **gowithme.club** i kolonnen Spill (Game) igjen: der står det om pluginen
kjører og om konsollen er koblet til.

**Fungerer den uten nett?**
Ja. Rapportene venter på harddisken og sendes når konsollen er på nett.

**Kan den telle spilletid fra før den ble installert?**
Nei. PS3 lagrer ingen historikk over spilletid, så bare spill som spilles mens
pluginen kjører, blir telt.

**Hva sender den?**
Spillets title ID og navn, når hver økt startet og sluttet og hvor lenge den
varte, opplåste trofeer med tidspunkt, profilnavnet på konsollen, versjonen av
systemprogramvaren, HEN eller Cobra, versjonen av pluginen, navnet på konsollen
og en anonym konsollidentifikator, en hash av konsollens PSID. Selve PSID sendes
aldri, og IDPS leses ikke. Før konsollen er koblet til, sendes ingenting annet
enn forespørselen om en kode.

**Hvordan fjerner jeg den?**
Åpne **gowithme.club**, trykk △ for Help og deretter △ **Remove the plugin**.
Linjen for pluginen forsvinner fra `autoexec.bat`; resten av filen blir som den
er. Hvis XMB ikke starter etter en omstart, se
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelsk).

## Bygg fra kildekode

Både pluginen og installasjonsprogrammet bygges med Sonys Cell SDK 4.75: den
åpne verktøykjeden PSL1GHT kan ikke bygge en PRX. SDK-en er proprietær og
følger ikke med.

```bash
make test-host       # tester på datamaskinen, ingen konsoll nødvendig
make vm              # x86_64-VM med Cell SDK fra sdk/cell
make signing-tools   # scetool, bygget fra kildekode
make sprx            # pluginen
make pkg             # installasjonsprogrammet med pluginen inni
```

Byggemaskin, signering og målinger på konsollen:
[docs/DEVELOPMENT.md](../DEVELOPMENT.md) (på engelsk).

## Andre plattformer

- **Moddede konsoller:** [PS5 playtime tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch playtime tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Offisielle kontoer:** PlayStation · Steam · Xbox · Nintendo · Discord, på [gowithme.club](https://gowithme.club)

## Støtte

[Støtte på Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests er velkomne.

## Lisens

[MIT](../../LICENSE).

Uoffisiell homebrew som ikke er tilknyttet eller godkjent av Sony Interactive
Entertainment. PlayStation og PS3 er varemerker som tilhører sine respektive
eiere.
