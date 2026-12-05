<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 playtime tracker. gowithme.club: teljes játékos múltad egyetlen profilban, a moddolt PS5, PS3 és Switch konzoloktól a hivatalos PlayStation-, Steam-, Xbox- és Nintendo-fiókokig" width="100%"></a>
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
  <a href="README.nb.md" lang="nb">Norsk</a> ·
  <a href="README.pl.md" lang="pl">Polski</a> ·
  <a href="README.pt-BR.md" lang="pt-BR">Português (Brasil)</a> ·
  <a href="README.tr.md" lang="tr">Türkçe</a> ·
  <a href="README.cs.md" lang="cs">Čeština</a> ·
  <b>Magyar</b> ·
  <a href="README.el.md" lang="el">Ελληνικά</a> ·
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Legújabb kiadás" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 HEN-nel vagy CFW-vel" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT licenc" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 playtime tracker

Nyílt forráskódú homebrew játékidő-követő PS3HEN-t vagy egyedi firmware-t
futtató PS3-hoz. Rögzíti a játékidőt, a játékmeneteket, a játszott órákat és a
trófeákat, majd szinkronizálja őket a [gowithme.club](https://gowithme.club)
profiloddal. Nem kell hozzá PSN-fiók. Egyetlen telepítőcsomag beállít mindent,
és QR-kóddal csatolja a konzolt.

**Szükséges:** CFW-t, vagy HFW-t és PS3HEN-t futtató PS3 telepített webMAN-nel, valamint egy ingyenes gowithme.club fiók.<br>
**Tesztelve:** 4.92-es HFW, PS3HEN 3.5.0.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Egy gowithme.club profil a PS3-játékaival: 85 óra játékidő és az egyes játékokban játszott órák" width="100%">
</p>

## Funkciók

- Minden játékmenet a kezdetével, a végével és a hosszával, lemezes, HDD-s és PSN-es játékoknál is.
- Trófeák a konzolon lévő profilból, PSN nélkül.
- Élő „most játszik” állapot a profilodon; az XMB kiírja, mennyit játszottál.
- A jelentések a merevlemezen várnak sorban, így az offline állapotot és a kikapcsolást is átvészelik; ha játék közben kikapcsolod a konzolt, a félbeszakadt játékmenet is megmarad.
- A konzollal együtt indul, és a háttérben fut.
- Értesítések és telepítő 19 nyelven, a konzol nyelvét követve.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Ugyanennek a profilnak a PS3-statisztikái: órák, játékok, trófeák és platinák, aktivitási naptár, rekordok és havi órák" width="100%">
</p>

## Telepítés

1. Töltsd le a `gowithme.club_v<version>.pkg` fájlt a
   [legújabb kiadásból](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest),
   és telepítsd a Játék (Game) oszlopban lévő **Package Manager** segítségével
   egy pendrive gyökérkönyvtárából vagy a `/dev_hdd0/packages` mappából.
2. Nyisd meg a **gowithme.club** elemet a Játék (Game) oszlopban. Telepíti a
   plugint, újraindítás nélkül elindítja, és kiír egy hatjegyű kódot QR-kóddal.
3. Olvasd be a QR-kódot a telefonoddal, vagy írd be a kódot a
   [gowithme.club/ps3](https://gowithme.club/ps3) oldalon. Jelentkezz be
   Google-, Telegram- vagy Discord-fiókkal; az első bejelentkezéskor új fiók jön
   létre.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="A telepítő a konzolon: „Link this console”, hatjegyű kód és QR-kód" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="A telepítő csatolás után: „Console linked” és a profil QR-kódja" width="49%">
</p>

Nincs szükség FTP-re, és konfigurációs fájlt sem kell írni. Frissítéshez
telepíts egy újabb `gowithme.club_v<version>.pkg` csomagot, és nyisd meg; újraindítás
nélkül lecseréli a plugint. Az 1.1.0 előtti telepítések ugyanígy állnak át, a
beállításaikkal és az el nem küldött játékmeneteikkel együtt. További segítség:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (angolul).

## GYIK

**Hogyan követhetem a játékidőt HEN-es vagy CFW-s PS3-on?**
Telepítsd a `gowithme.club_v<version>.pkg` csomagot, nyisd meg, és csatold a konzolt a
megjelenő kóddal. A játékmenetek, az órák és a trófeák ezután megjelennek a
profilodban.

**Kell PSN-fiók?**
Nem. A trófeák a konzolon lévő profilból származnak.

**Szinkronizálja a trófeákat a PSN-nel?**
Nem. A trófeákat a konzolon lévő profilból olvassa ki, és a gowithme.club
oldalra küldi, nem a PSN-re.

**Működik PS3HEN-nel?**
Igen. 4.92-es HFW-n, PS3HEN 3.5.0-val tesztelték. CFW-vel ugyanígy működik.

**Magától elindul?**
Igen. Csatoláskor a plugin bekerül a `/dev_hdd0/autoexec.bat` fájlba, amelyet a
webMAN rendszerindításkor futtat; a fájl többi sora változatlan marad. HEN
esetén a plugin a HEN bekapcsolása után indul el.

**Be van állítva? Fut?**
Nyisd meg újra a **gowithme.club** elemet a Játék (Game) oszlopban: kiírja,
hogy fut-e a plugin, és csatolva van-e a konzol.

**Működik offline?**
Igen. A jelentések a merevlemezen várnak, és elmennek, amint a konzol újra
online.

**Számolja a telepítés előtti játékidőt?**
Nem. A PS3 nem tárol játékidő-előzményeket, ezért csak azok a játékok
számítanak, amelyekkel a plugin futása közben játszottál.

**Mit küld el?**
A játék title ID-ját és nevét, az egyes játékmenetek kezdetét, végét és
hosszát, a megszerzett trófeákat az időpontjukkal, a konzolprofil nevét, a
firmware, a HEN vagy a Cobra verzióját, a plugin verzióját, a konzol nevét és
egy anonim konzolazonosítót, ami a PSID hash-e. Magát a PSID-t soha nem küldi
el, az IDPS-t pedig ki sem olvassa. Amíg a konzol nincs csatolva, a kódkérésen
kívül semmit sem küld.

**Hogyan távolíthatom el?**
Nyisd meg a **gowithme.club** elemet, nyomd meg a △ gombot a Help
megnyitásához, majd a △ gombot a **Remove the plugin** lehetőséghez. A plugin
sora kikerül az `autoexec.bat` fájlból; a fájl többi része megmarad. Ha
újraindítás után nem indul el az XMB, lásd:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (angolul).

## Fordítás forráskódból

A plugin és a telepítő is a Sony Cell SDK 4.75-tel készül: a nyílt PSL1GHT
eszközlánc nem tud PRX-et fordítani. Az SDK zárt licencű, és nincs mellékelve.

```bash
make test-host       # tesztek a számítógépen, konzol nélkül
make vm              # x86_64 virtuális gép a Cell SDK-val az sdk/cell mappából
make signing-tools   # scetool, forráskódból fordítva
make sprx            # a plugin
make pkg             # a telepítő, benne a pluginnal
```

Fordítási környezet, aláírás és mérések a konzolon: [docs/DEVELOPMENT.md](../DEVELOPMENT.md) (angolul).

## Más platformok

- **Moddolt konzolok:** [PS5 playtime tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch playtime tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Hivatalos fiókok:** PlayStation · Steam · Xbox · Nintendo · Discord, a [gowithme.club](https://gowithme.club) oldalon

## Támogatás

[Támogatás Telegramon](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
szívesen fogadjuk a pull requesteket.

## Licenc

[MIT](../../LICENSE).

Nem hivatalos homebrew, nem áll kapcsolatban a Sony Interactive Entertainment
vállalattal, és az nem is hagyta jóvá. A PlayStation és a PS3 a vonatkozó
tulajdonosaik védjegyei.
