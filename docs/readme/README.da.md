<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: hele din spilhistorik i én profil, fra moddede PS5-, PS3- og Switch-konsoller og officielle PlayStation-, Steam-, Xbox- og Nintendo-konti" width="100%"></a>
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
  <b>Dansk</b> ·
  <a href="README.nb.md" lang="nb">Norsk</a> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Seneste udgivelse" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 med HEN eller CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-licens" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

En homebrew-tracker med åben kildekode, der holder styr på spilletiden på en
PS3 med PS3HEN eller custom firmware. Den registrerer spilletid, spilsessioner,
antal spillede timer og trofæer og synkroniserer dem med din profil på
[gowithme.club](https://gowithme.club). Det kræver ingen PSN-konto. En enkelt
installationspakke sætter det hele op og tilknytter konsollen med en QR-kode.

**Kræver:** en PS3 med CFW eller med HFW og PS3HEN, med webMAN installeret, og en gratis konto på gowithme.club.<br>
**Testet på:** 4.86–4.93 HFW med PS3HEN 3.0.3–3.6.0, CFW med Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="En profil på gowithme.club med sine PS3-spil: 128 timers spilletid og antal spillede timer i hvert spil" width="100%">
</p>

## Funktioner

- Hver spilsession med start, slut og varighed, for disk-, HDD- og PSN-spil.
- Trofæer læst fra profilen på konsollen, uden PSN.
- Live-status »spiller nu« på din profil; XMB viser, hvor længe du har spillet.
- Rapporter venter i kø på harddisken og overlever, at konsollen er offline eller slukket; en session, der bliver afbrudt, fordi konsollen slukkes midt i et spil, bliver gemt.
- Starter sammen med konsollen og kører i baggrunden.
- Meddelelser og installationsprogrammet på 19 sprog, der følger konsollens sprog.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Samme profils statistik for PS3: timer, spil, trofæer og platintrofæer, en aktivitetskalender, rekorder og timer pr. måned" width="100%">
</p>

## Installation

1. Download `gowithme.club_v<version>.pkg` fra den
   [seneste udgivelse](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest),
   og installer den med **Package Manager** i kolonnen Spil, fra roden af en
   USB-nøgle eller fra `/dev_hdd0/packages`.
2. Åbn **gowithme.club** i kolonnen Netværk, og vælg **Tilknyt PS3**.
   Programmet installerer pluginet og viser en sekscifret kode med en QR-kode.
3. Scan QR-koden med telefonen, eller indtast koden på
   [gowithme.club/ps3](https://gowithme.club/ps3). Log ind med Google,
   Telegram eller Discord; første gang du logger ind, oprettes der en ny konto.
   Pluginet starter med det samme, uden genstart.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Installationsprogrammet på konsollen: »Link this console«, en sekscifret kode og en QR-kode" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Installationsprogrammet efter tilknytning: »Console linked« og en QR-kode til profilen" width="49%">
</p>

Ingen FTP og ingen konfigurationsfil at skrive. Du opdaterer ved at åbne
**gowithme.club** og vælge **Opdater**, når der tilbydes en ny version; genstart
er ikke nødvendig. En version fra før 1.3.0 opdateres manuelt: installer den nye
`gowithme.club_v<version>.pkg` oven på den gamle, og åbn den. Indstillinger og
sessioner, der endnu ikke er sendt, bevares. Mere hjælp:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelsk).

## Ofte stillede spørgsmål

**Hvordan holder jeg styr på spilletiden på en PS3 med HEN eller CFW?**
Installer `gowithme.club_v<version>.pkg`, åbn den, og tilknyt konsollen med den kode, den
viser. Derefter vises sessioner, timer og trofæer på din profil.

**Skal jeg have en PSN-konto?**
Nej. Trofæerne læses fra profilen på konsollen.

**Synkroniserer den trofæer til PSN?**
Nej. Den læser trofæerne fra profilen på konsollen og sender dem til
gowithme.club, ikke til PSN.

**Virker den med PS3HEN?**
Ja. Den er testet på 4.86–4.93 HFW med PS3HEN 3.0.3–3.6.0. CFW virker på samme måde.

**Starter den af sig selv?**
Ja. Ved tilknytningen føjes pluginet til `/dev_hdd0/autoexec.bat`, som webMAN
kører ved opstart; de andre linjer i filen forbliver uændrede. På HEN starter
pluginet, når HEN er aktiveret.

**Er den sat op? Kører den?**
Åbn **gowithme.club** i kolonnen Netværk igen: den viser, om pluginet kører, og om
konsollen er tilknyttet.

**Flere deler én PS3. Er det et problem?**
Nej. Hver profil på konsollen tilknyttes for sig og får sin egen statistik: åbn
**gowithme.club** på den profil, og indtast dens kode på
[gowithme.club/ps3](https://gowithme.club/ps3).

**Virker den offline?**
Ja. Rapporterne venter på harddisken og sendes, når konsollen er online.

**Kan den tælle spilletid fra før installationen?**
Nej. PS3 gemmer ingen historik over spilletid, så kun spil, der spilles, mens
pluginet kører, tælles med.

**Hvad sender den?**
Spillets title ID og navn, hvornår hver session startede og sluttede, og hvor
længe den varede, optjente trofæer med tidspunkter, konsolprofilens navn,
versionen af firmware, HEN eller Cobra, pluginets version, konsollens navn og
et anonymt konsol-id, en hashværdi af dens PSID. Selve PSID sendes aldrig, og
IDPS læses ikke. Indtil konsollen er tilknyttet, sendes der kun anmodningen om
en kode.

**Hvordan fjerner jeg den?**
Åbn **gowithme.club**, tryk på R1 for Indstillinger og vælg derefter
**Fjern trackeren**. Pluginets linje fjernes fra `autoexec.bat`; resten af filen
bliver stående. Hvis du vil fjerne konsollens tilknytning, skal du afbryde
forbindelsen til den i dine indstillinger på gowithme.club. Hvis XMB ikke
starter efter en genstart, så se
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelsk).

## Byg fra kildekoden

Både pluginet og installationsprogrammet bygges med Sonys Cell SDK 4.75: den
åbne PSL1GHT-toolchain kan ikke bygge en PRX. SDK'et er proprietært og følger
ikke med.

```bash
make test-host       # test på computeren, ingen konsol nødvendig
make vm              # x86_64-VM med Cell SDK fra sdk/cell
make signing-tools   # scetool, bygget fra kildekoden
make sprx            # pluginet
make pkg             # installationsprogrammet med pluginet indbygget
```

## Andre platforme

- **Moddede konsoller:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Officielle konti:** PlayStation · Steam · Xbox · Nintendo · Discord, på [gowithme.club](https://gowithme.club)

## Support

[Support på Telegram](https://t.me/gowithme_club_support) ·
[Issues på GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests er velkomne.

## Licens

[MIT](../../LICENSE).

Uofficiel homebrew uden tilknytning til eller godkendelse fra Sony Interactive
Entertainment. PlayStation og PS3 er varemærker tilhørende deres respektive
ejere.
