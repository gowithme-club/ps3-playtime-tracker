<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: celá herní historie v jednom profilu, z upravených konzolí PS5, PS3 a Switch i z oficiálních účtů PlayStation, Steam, Xbox a Nintendo" width="100%"></a>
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
  <b>Čeština</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Nejnovější vydání" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 s HEN nebo CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licence MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Open-source homebrew tracker herního času pro konzoli PS3 s PS3HEN nebo custom
firmwarem. Zaznamenává herní čas, herní relace, odehrané hodiny a trofeje
a synchronizuje je do tvého profilu na [gowithme.club](https://gowithme.club).
Účet PSN není potřeba. Jeden instalační balíček všechno nastaví a propojí
konzoli přes QR kód.

**Požadavky:** konzole PS3 s CFW, nebo s HFW a PS3HEN, na které je nainstalovaný webMAN, a bezplatný účet na gowithme.club.<br>
**Testováno na:** 4.86–4.93 HFW s PS3HEN 3.0.3–3.6.0, CFW s Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Profil na gowithme.club s hrami pro PS3: 128 hodin herního času a odehrané hodiny v každé hře" width="100%">
</p>

## Funkce

- Každá herní relace se začátkem, koncem a délkou, u her z disku, z HDD i z PSN.
- Trofeje načtené z profilu na konzoli, bez PSN.
- Živý stav „právě hraje“ v tvém profilu; XMB ukáže odehraný čas.
- Záznamy čekají ve frontě na HDD a přečkají výpadek připojení i vypnutí;
  relace přerušená vypnutím konzole uprostřed hry se neztratí.
- Spouští se s konzolí a běží na pozadí.
- Oznámení a instalátor v 19 jazycích, podle jazyka konzole.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Statistiky stejného profilu pro PS3: hodiny, hry, trofeje a platiny, kalendář aktivity, rekordy a hodiny po měsících" width="100%">
</p>

## Instalace

1. Stáhni `gowithme.club_v<version>.pkg`
   z [nejnovějšího vydání](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   a nainstaluj ho přes **Package Manager** ve sloupci Hra (Game), z kořenové
   složky USB flash disku nebo z `/dev_hdd0/packages`.
2. Ve sloupci Síť (Network) otevři **gowithme.club** a zvol **Link this PS3**.
   Instalátor nainstaluje plugin a ukáže šestimístný kód s QR kódem.
3. Naskenuj QR kód telefonem, nebo zadej kód na
   [gowithme.club/ps3](https://gowithme.club/ps3). Přihlas se přes Google,
   Telegram nebo Discord; při prvním přihlášení se vytvoří nový účet. Plugin
   se spustí hned, bez restartu.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Instalátor na konzoli: „Link this console“, šestimístný kód a QR kód" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Instalátor po propojení: „Console linked“ a QR kód profilu" width="49%">
</p>

Žádné FTP ani ruční psaní konfiguračního souboru. Pro aktualizaci otevři
**gowithme.club** a zvol **Update**, až nabídne novou verzi; restart není
potřeba. Verze starší než 1.3.0 se aktualizují ručně: nainstaluj nový
`gowithme.club_v<version>.pkg` přes starý a otevři ho. Nastavení a neodeslané
relace zůstanou zachované.
Další pomoc: [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (anglicky).

## Časté dotazy

**Jak sledovat herní čas na konzoli PS3 s HEN nebo CFW?**
Nainstaluj `gowithme.club_v<version>.pkg`, otevři ho a propoj konzoli kódem, který ukáže.
Relace, hodiny a trofeje se pak objeví v tvém profilu.

**Potřebuju účet PSN?**
Ne. Trofeje se čtou z profilu na konzoli.

**Synchronizuje trofeje do PSN?**
Ne. Čte trofeje z profilu na konzoli a posílá je na gowithme.club, ne do PSN.

**Funguje s PS3HEN?**
Ano. Testováno na 4.86–4.93 HFW s PS3HEN 3.0.3–3.6.0. S CFW funguje stejně.

**Spouští se sám?**
Ano. Při propojení se plugin přidá do `/dev_hdd0/autoexec.bat`, který webMAN
spouští při startu konzole; ostatní řádky souboru zůstanou beze změny. Na HEN
se plugin spustí, jakmile HEN zapneš.

**Je nainstalovaný? Běží?**
Znovu otevři **gowithme.club** ve sloupci Síť (Network): ukáže, jestli plugin běží
a jestli je konzole propojená.

**Jednu PS3 používá víc lidí. Vadí to?**
Ne. Každý profil na konzoli se propojuje zvlášť a má vlastní statistiky: otevři
**gowithme.club** pod daným profilem a zadej jeho kód na
[gowithme.club/ps3](https://gowithme.club/ps3).

**Funguje offline?**
Ano. Záznamy čekají na HDD a odešlou se, jakmile bude konzole online.

**Započítá i herní čas z doby před instalací?**
Ne. PS3 historii herního času neukládá, takže se počítají jen hry hrané
se spuštěným pluginem.

**Co odesílá?**
Title ID a název hry, začátek, konec a délku každé relace, získané trofeje
s časy jejich získání, jméno profilu na konzoli, verzi firmwaru, verzi HEN nebo
Cobra, verzi pluginu, název konzole a anonymní identifikátor konzole: hash
jejího PSID. Samotné PSID se nikdy neodesílá a IDPS se vůbec nečte. Dokud
konzole není propojená, odesílá se jen žádost o kód.

**Jak ho odstranit?**
Otevři **gowithme.club**, tlačítkem R1 přejdi do Settings a pak zvol
**Remove the tracker**. Jeho řádek z `autoexec.bat` zmizí; zbytek souboru
zůstane. Konzoli odpojíš v nastavení svého účtu na gowithme.club. Pokud se po
restartu nespustí XMB, podívej se do
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (anglicky).

## Sestavení ze zdrojového kódu

Plugin i instalátor se sestavují pomocí Cell SDK 4.75 od Sony: otevřený
toolchain PSL1GHT neumí sestavit PRX. SDK je proprietární a v repozitáři není.

```bash
make test-host       # testy na počítači, bez konzole
make vm              # x86_64 VM s Cell SDK ze sdk/cell
make signing-tools   # scetool, sestavený ze zdrojového kódu
make sprx            # plugin
make pkg             # instalátor s pluginem uvnitř
```

## Další platformy

- **Upravené konzole:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Oficiální účty:** PlayStation · Steam · Xbox · Nintendo · Discord, na [gowithme.club](https://gowithme.club)

## Podpora

[Podpora přes Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requesty vítáme.

## Licence

[MIT](../../LICENSE).

Neoficiální homebrew bez vazby na společnost Sony Interactive Entertainment
a bez jejího schválení. PlayStation a PS3 jsou ochranné známky příslušných
vlastníků.
