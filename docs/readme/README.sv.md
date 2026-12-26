<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: hela din spelhistorik i en profil, från moddade PS5-, PS3- och Switch-konsoler och officiella PlayStation-, Steam-, Xbox- och Nintendo-konton" width="100%"></a>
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
  <b>Svenska</b> ·
  <a href="README.da.md" lang="da">Dansk</a> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Senaste versionen" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 med HEN eller CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-licens" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Homebrew med öppen källkod som spårar speltiden på en PS3 med PS3HEN eller
custom firmware. Den registrerar speltid, spelpass, spelade timmar och trophies
och synkar dem till din profil på [gowithme.club](https://gowithme.club). Inget
PSN-konto behövs. Ett enda installationspaket sätter upp allt och länkar
konsolen med en QR-kod.

**Krav:** en PS3 med CFW, eller med HFW och PS3HEN, med webMAN installerat, och ett gratis konto på gowithme.club.<br>
**Testad på:** 4.86–4.93 HFW med PS3HEN 3.0.3–3.6.0, CFW med Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="En profil på gowithme.club med sina PS3-spel: 128 timmars speltid och antal spelade timmar i varje spel" width="100%">
</p>

## Funktioner

- Varje spelpass med start, slut och längd, för skivspel, spel på hårddisken och PSN-spel.
- Trophies lästa från profilen på konsolen, utan PSN.
- Status ”spelar nu” i realtid på din profil; XMB visar hur länge du spelade.
- Rapporter köas på hårddisken och klarar både offlineläge och avstängning; ett spelpass som avbryts när konsolen stängs av mitt i ett spel sparas.
- Startar med konsolen och körs i bakgrunden.
- Aviseringar och installationsprogrammet på 19 språk, enligt konsolens språk.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Samma profils statistik för PS3: timmar, spel, trophies och platinum, en aktivitetskalender, rekord och timmar per månad" width="100%">
</p>

## Installation

1. Ladda ned `gowithme.club_v<version>.pkg` från
   [den senaste versionen](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   och installera paketet med **Package Manager** i kolumnen Spel, från roten
   av ett USB-minne eller från `/dev_hdd0/packages`.
2. Öppna **gowithme.club** i kolumnen Nätverk och välj **Länka PS3**.
   Installationsprogrammet installerar pluginet och visar en sexsiffrig kod med
   en QR-kod.
3. Skanna QR-koden med mobilen eller ange koden på
   [gowithme.club/ps3](https://gowithme.club/ps3). Logga in med Google,
   Telegram eller Discord; ett nytt konto skapas första gången du loggar in.
   Pluginet startar direkt, utan omstart.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Installationsprogrammet på konsolen: ”Link this console”, en sexsiffrig kod och en QR-kod" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Installationsprogrammet efter länkningen: ”skyrunner” och en QR-kod till profilen" width="49%">
</p>

Ingen FTP och ingen konfigurationsfil att skriva. Uppdatera genom att öppna
**gowithme.club** och välja **Uppdatera** när en ny version erbjuds, och starta
sedan om konsolen. En version som är äldre än 1.3.0 uppdateras manuellt:
installera den nya `gowithme.club_v<version>.pkg` över den gamla och öppna den.
Inställningar och oskickade spelpass finns kvar. Mer hjälp:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelska).

## Vanliga frågor

**Hur spårar jag speltid på en PS3 med HEN eller CFW?**
Installera `gowithme.club_v<version>.pkg`, öppna den och länka konsolen med koden som
visas. Spelpass, timmar och trophies visas sedan på din profil.

**Behöver jag ett PSN-konto?**
Nej. Trophies läses från profilen på konsolen.

**Synkar den trophies till PSN?**
Nej. Den läser trophies från profilen på konsolen och skickar dem till
gowithme.club, inte till PSN.

**Fungerar den med PS3HEN?**
Ja. Den är testad på 4.86–4.93 HFW med PS3HEN 3.0.3–3.6.0. CFW fungerar på samma sätt.

**Startar den av sig själv?**
Ja. Vid länkningen läggs pluginet till i `/dev_hdd0/autoexec.bat`, som webMAN
kör vid uppstart; övriga rader i filen lämnas orörda. Med HEN startar pluginet
när HEN har aktiverats.

**Är den installerad? Körs den?**
Öppna **gowithme.club** i kolumnen Nätverk igen: där ser du om pluginet körs och
om konsolen är länkad.

**Flera personer delar på en PS3. Är det ett problem?**
Nej. Varje konsolprofil länkas separat och får sin egen statistik: öppna
**gowithme.club** på den profilen och ange dess kod på
[gowithme.club/ps3](https://gowithme.club/ps3).

**Fungerar den offline?**
Ja. Rapporterna väntar på hårddisken och skickas när konsolen är online.

**Kan den räkna speltid från innan den installerades?**
Nej. PS3 sparar ingen historik över speltid, så bara spel som spelas medan
pluginet körs räknas.

**Vad skickas?**
Spelets title ID och namn, när varje spelpass startade och slutade och hur
länge det varade, upplåsta trophies med tidpunkter, konsolprofilens namn,
versionen av firmware, HEN eller Cobra, pluginets version, konsolens namn och
en anonym konsolidentifierare, en hash av dess PSID. Själva PSID skickas
aldrig, och IDPS läses inte. Innan konsolen är länkad skickas inget annat än
begäran om en kod.

**Hur tar jag bort den?**
Öppna **gowithme.club**, tryck på R1 för Inställningar och välj sedan
**Ta bort spårningen**. Pluginets rad tas bort ur `autoexec.bat`; resten av
filen lämnas kvar. Om du vill ta bort länkningen kopplar du från konsolen i dina
inställningar på gowithme.club. Om XMB inte startar efter en omstart, se
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (på engelska).

## Bygga från källkod

Både pluginet och installationsprogrammet byggs med Sonys Cell SDK 4.75: den
öppna verktygskedjan PSL1GHT kan inte bygga en PRX. SDK:n är proprietär och
ingår inte.

```bash
make test-host       # tester på datorn, ingen konsol behövs
make vm              # x86_64-VM med Cell SDK från sdk/cell
make signing-tools   # scetool, byggt från källkod
make sprx            # pluginet
make pkg             # installationsprogrammet med pluginet inuti
```

## Andra plattformar

- **Moddade konsoler:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Officiella konton:** PlayStation · Steam · Xbox · Nintendo · Discord, på [gowithme.club](https://gowithme.club)

## Support

[Support på Telegram](https://t.me/gowithme_club_support) ·
[Issues på GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests är välkomna.

## Licens

[MIT](../../LICENSE).

Inofficiell homebrew, inte ansluten till eller godkänd av Sony Interactive
Entertainment. PlayStation och PS3 är varumärken som tillhör respektive ägare.
