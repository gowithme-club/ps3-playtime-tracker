<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: teljes játékos múltad egyetlen profilban, a moddolt PS5, PS3 és Switch konzoloktól a hivatalos PlayStation-, Steam-, Xbox- és Nintendo-fiókokig" width="100%"></a>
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

# PS3 Playtime Tracker

Nyílt forráskódú homebrew játékidő-követő PS3HEN-t vagy egyedi firmware-t
futtató PS3-hoz. Rögzíti a játékidőt, a játékmeneteket, a játszott órákat és a
trófeákat, majd szinkronizálja őket a [gowithme.club](https://gowithme.club)
profiloddal. Nem kell hozzá PSN-fiók. Egyetlen telepítőcsomag beállít mindent,
és QR-kóddal csatolja a konzolt.

**Szükséges:** CFW-t, vagy HFW-t és PS3HEN-t futtató PS3 telepített webMAN-nel, valamint egy ingyenes gowithme.club fiók.<br>
**Tesztelve:** 4.86–4.93 HFW, PS3HEN 3.0.3–3.6.0; CFW, Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Egy gowithme.club profil a PS3-játékaival: 128 óra játékidő és az egyes játékokban játszott órák" width="100%">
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
2. Nyisd meg a **gowithme.club** elemet a Hálózat (Network) oszlopban, és
   válaszd a **Link this PS3** lehetőséget. A telepítő feltelepíti a plugint, és
   kiír egy hatjegyű kódot QR-kóddal.
3. Olvasd be a QR-kódot a telefonoddal, vagy írd be a kódot a
   [gowithme.club/ps3](https://gowithme.club/ps3) oldalon. Jelentkezz be
   Google-, Telegram- vagy Discord-fiókkal; az első bejelentkezéskor új fiók jön
   létre. A plugin azonnal, újraindítás nélkül elindul.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="A telepítő a konzolon: „Link this console”, hatjegyű kód és QR-kód" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="A telepítő csatolás után: „Console linked” és a profil QR-kódja" width="49%">
</p>

Nincs szükség FTP-re, és konfigurációs fájlt sem kell írni. Frissítéshez nyisd
meg a **gowithme.club** elemet, és válaszd az **Update** lehetőséget, amikor új
verziót kínál; újraindításra nincs szükség. Az 1.3.0 előtti verziókat kézzel
kell frissíteni: telepítsd az új `gowithme.club_v<version>.pkg` csomagot a
régire, és nyisd meg. A beállítások és az el nem küldött játékmenetek
megmaradnak. További segítség:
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
Igen. 4.86–4.93-as HFW-n, PS3HEN 3.0.3–3.6.0-val tesztelték. CFW-vel ugyanígy működik.

**Magától elindul?**
Igen. Csatoláskor a plugin bekerül a `/dev_hdd0/autoexec.bat` fájlba, amelyet a
webMAN rendszerindításkor futtat; a fájl többi sora változatlan marad. HEN
esetén a plugin a HEN bekapcsolása után indul el.

**Be van állítva? Fut?**
Nyisd meg újra a **gowithme.club** elemet a Hálózat (Network) oszlopban: kiírja,
hogy fut-e a plugin, és csatolva van-e a konzol.

**Többen használnak egy PS3-at. Gond ez?**
Nem. Minden konzolprofil külön csatolódik, és saját statisztikát kap: nyisd meg
a **gowithme.club** elemet az adott profillal, és írd be a kódját a
[gowithme.club/ps3](https://gowithme.club/ps3) oldalon.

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
Nyisd meg a **gowithme.club** elemet, nyomd meg az R1 gombot a Settings
megnyitásához, majd válaszd a **Remove the tracker** lehetőséget. A plugin
sora kikerül az `autoexec.bat` fájlból; a fájl többi része megmarad. A konzolt
a gowithme.club oldalon, a beállításaidban tudod leválasztani. Ha újraindítás
után nem indul el az XMB, lásd:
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

## Más platformok

- **Moddolt konzolok:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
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
