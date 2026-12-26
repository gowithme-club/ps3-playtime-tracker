<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: je hele gamegeschiedenis in één profiel, van gemodde PS5-, PS3- en Switch-consoles en officiële PlayStation-, Steam-, Xbox- en Nintendo-accounts" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <a href="README.de.md" lang="de">Deutsch</a> ·
  <a href="README.it.md" lang="it">Italiano</a> ·
  <b>Nederlands</b> ·
  <a href="README.pt.md" lang="pt">Português (Portugal)</a> ·
  <a href="README.ko.md" lang="ko">한국어</a> ·
  <a href="README.zh-Hant.md" lang="zh-Hant">繁體中文</a> ·
  <a href="README.zh-Hans.md" lang="zh-Hans">简体中文</a> ·
  <a href="README.fi.md" lang="fi">Suomi</a> ·
  <a href="README.sv.md" lang="sv">Svenska</a> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Nieuwste release" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 met HEN of CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-licentie" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Een opensource homebrew-tracker voor een PS3 met PS3HEN of custom firmware. Hij
houdt je speeltijd, speelsessies, gespeelde uren en trofeeën bij en
synchroniseert ze met je profiel op [gowithme.club](https://gowithme.club).
Geen PSN-account nodig. Eén installatiepakket zet alles op en koppelt de
console via een QR-code.

**Vereist:** een PS3 met CFW, of met HFW en PS3HEN, waarop webMAN is geïnstalleerd, en een gratis account op gowithme.club.<br>
**Getest op:** 4.86–4.93 HFW met PS3HEN 3.0.3–3.6.0, CFW met Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Een profiel op gowithme.club met PS3-games: 128 uur speeltijd en de gespeelde uren per game" width="100%">
</p>

## Functies

- Elke speelsessie met begin, einde en duur, voor games op disc, op de HDD en uit PSN.
- Trofeeën gelezen uit het profiel op de console, zonder PSN.
- Live status “speelt nu” op je profiel; de XMB toont hoe lang je hebt gespeeld.
- De gegevens wachten in een wachtrij op de HDD en blijven bewaard als de console offline is of uitstaat; een sessie die wordt afgebroken doordat je de console midden in een game uitzet, gaat niet verloren.
- Start samen met de console en draait op de achtergrond.
- Meldingen en het installatieprogramma in 19 talen, in de taal van de console.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="De statistieken van hetzelfde profiel voor PS3: uren, games, trofeeën en platina's, een activiteitenkalender, records en uren per maand" width="100%">
</p>

## Installatie

1. Download `gowithme.club_v<version>.pkg` van de
   [nieuwste release](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   en installeer het met **Package Manager** in de kolom Spel (Game), vanaf de
   root van een USB-stick of vanuit `/dev_hdd0/packages`.
2. Open **gowithme.club** in de kolom Netwerk en kies **Deze PS3 koppelen**. Het
   installatieprogramma installeert de plug-in en toont een zescijferige code
   met een QR-code.
3. Scan de QR-code met je telefoon, of voer de code in op
   [gowithme.club/ps3](https://gowithme.club/ps3). Log in met Google, Telegram
   of Discord; bij de eerste keer inloggen wordt er een nieuw account
   aangemaakt. De plug-in start meteen, zonder herstart.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Het installatieprogramma op de console: “Link this console”, een zescijferige code en een QR-code" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Het installatieprogramma na het koppelen: “skyrunner” en een QR-code van het profiel" width="49%">
</p>

Geen FTP en geen configuratiebestand om te schrijven. Om bij te werken, open je
**gowithme.club** en kies je **Bijwerken** zodra er een nieuwe versie wordt
aangeboden en start je daarna de console opnieuw op. Een versie van vóór 1.3.0
werk je handmatig bij: installeer de nieuwe `gowithme.club_v<version>.pkg` over
de oude heen en open die. De instellingen en de nog niet verstuurde sessies
blijven bewaard. Meer hulp: [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (in
het Engels).

## Veelgestelde vragen

**Hoe houd ik mijn speeltijd bij op een PS3 met HEN of CFW?**
Installeer `gowithme.club_v<version>.pkg`, open het en koppel de console met de code die
het toont. Sessies, uren en trofeeën verschijnen daarna op je profiel.

**Heb ik een PSN-account nodig?**
Nee. Trofeeën worden uit het profiel op de console gelezen.

**Synchroniseert hij trofeeën met PSN?**
Nee. Hij leest de trofeeën uit het profiel op de console en stuurt ze naar
gowithme.club, niet naar PSN.

**Werkt het met PS3HEN?**
Ja. Het is getest op 4.86–4.93 HFW met PS3HEN 3.0.3–3.6.0. Met CFW werkt het op dezelfde
manier.

**Start hij vanzelf?**
Ja. Bij het koppelen wordt de plug-in toegevoegd aan `/dev_hdd0/autoexec.bat`,
dat webMAN bij het opstarten uitvoert; de andere regels in dat bestand blijven
ongewijzigd. Op HEN start de plug-in zodra HEN is ingeschakeld.

**Is alles ingesteld? Draait hij?**
Open **gowithme.club** opnieuw in de kolom Netwerk: daar zie je of de plug-in
draait en of de console gekoppeld is.

**Meerdere mensen delen één PS3. Is dat een probleem?**
Nee. Elk consoleprofiel wordt apart gekoppeld en krijgt zijn eigen statistieken:
open **gowithme.club** onder dat profiel en voer de code ervan in op
[gowithme.club/ps3](https://gowithme.club/ps3).

**Werkt het offline?**
Ja. De gegevens wachten op de HDD en worden verstuurd zodra de console online
is.

**Kan hij speeltijd tellen van vóór de installatie?**
Nee. De PS3 houdt geen geschiedenis van speeltijd bij, dus alleen games die je
speelt terwijl de plug-in draait, worden geteld.

**Wat wordt er verstuurd?**
De title ID en naam van de game, wanneer elke sessie begon en eindigde en hoe
lang ze duurde, ontgrendelde trofeeën met hun tijdstip, de naam van het
consoleprofiel, de versie van de firmware, HEN of Cobra, de versie van de
plug-in, de naam van de console en een anonieme console-ID: een hash van de
PSID. De PSID zelf wordt nooit verstuurd en de IDPS wordt niet gelezen. Zolang
de console niet gekoppeld is, wordt alleen het verzoek om een code verstuurd.

**Hoe verwijder ik hem?**
Open **gowithme.club**, druk op R1 voor Instellingen en kies daarna
**Tracker verwijderen**. De regel van de plug-in verdwijnt uit `autoexec.bat`;
de rest van het bestand blijft staan. De console ontkoppel je in je instellingen
op gowithme.club. Als de XMB na een herstart niet opstart, zie dan
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (in het Engels).

## Bouwen vanaf de broncode

Zowel de plug-in als het installatieprogramma wordt gebouwd met Sony's Cell SDK
4.75: de open toolchain PSL1GHT kan geen PRX bouwen. De SDK is propriëtair en
wordt niet meegeleverd.

```bash
make test-host       # tests op de computer, geen console nodig
make vm              # x86_64-VM met de Cell SDK uit sdk/cell
make signing-tools   # scetool, gebouwd vanaf de broncode
make sprx            # de plug-in
make pkg             # het installatieprogramma met de plug-in erin
```

## Andere platforms

- **Gemodde consoles:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Officiële accounts:** PlayStation · Steam · Xbox · Nintendo · Discord, op [gowithme.club](https://gowithme.club)

## Ondersteuning

[Ondersteuning via Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests zijn welkom.

## Licentie

[MIT](../../LICENSE).

Onofficiële homebrew, niet verbonden aan of goedgekeurd door Sony Interactive
Entertainment. PlayStation en PS3 zijn handelsmerken van hun respectieve
eigenaren.
