<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 playtime tracker. gowithme.club: tot istoricul tău de jocuri într-un profil, de pe console PS5, PS3 și Switch modate și din conturi oficiale PlayStation, Steam, Xbox și Nintendo" width="100%"></a>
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
  <a href="README.hu.md" lang="hu">Magyar</a> ·
  <a href="README.el.md" lang="el">Ελληνικά</a> ·
  <b>Română</b> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Ultima versiune" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 cu HEN sau CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licență MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 playtime tracker

Un tracker homebrew open-source pentru timpul de joc pe un PS3 cu PS3HEN sau
cu firmware custom. Înregistrează timpul de joc, sesiunile de joc, orele jucate
și trofeele și le sincronizează cu profilul tău de pe
[gowithme.club](https://gowithme.club). Nu ai nevoie de cont PSN. Un singur
pachet de instalare îl configurează și leagă consola printr-un cod QR.

**Cerințe:** un PS3 cu CFW sau cu HFW și PS3HEN, cu webMAN instalat, și un cont gratuit pe gowithme.club.<br>
**Testat pe:** 4.92 HFW cu PS3HEN 3.5.0.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Un profil pe gowithme.club cu jocurile sale de PS3: 85 de ore de joc și orele jucate în fiecare joc" width="100%">
</p>

## Funcții

- Fiecare sesiune de joc, cu începutul, sfârșitul și durata ei, pentru jocurile de pe disc, de pe HDD și din PSN.
- Trofeele, citite din profilul de pe consolă, fără PSN.
- Starea „joacă acum” în timp real pe profilul tău; XMB-ul arată cât ai jucat.
- Rapoartele așteaptă la coadă pe HDD și nu se pierd când consola e offline sau oprită; o sesiune întreruptă de oprirea consolei în timpul jocului se păstrează.
- Pornește odată cu consola și rulează în fundal.
- Notificările și programul de instalare în 19 limbi, în limba consolei.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Statisticile aceluiași profil pentru PS3: ore, jocuri, trofee și platine, un calendar de activitate, recorduri și ore pe luni" width="100%">
</p>

## Instalare

1. Descarcă `gowithme.club_v<version>.pkg` din
   [ultima versiune](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   și instalează-l cu **Package Manager** din coloana Joc (Game), din rădăcina
   unui stick USB sau din `/dev_hdd0/packages`.
2. Deschide **gowithme.club** din coloana Joc. Aplicația instalează pluginul, îl
   pornește fără repornire și afișează un cod din șase cifre cu un cod QR.
3. Scanează codul QR cu telefonul sau introdu codul pe
   [gowithme.club/ps3](https://gowithme.club/ps3). Conectează-te cu Google,
   Telegram sau Discord; la prima conectare se creează un cont nou.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Programul de instalare pe consolă: „Link this console”, un cod din șase cifre și un cod QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Programul de instalare după legare: „Console linked” și codul QR al profilului" width="49%">
</p>

Nu ai nevoie de FTP și nici de fișier de configurare. Pentru actualizare,
instalează un `gowithme.club_v<version>.pkg` mai nou și deschide-l; acesta înlocuiește
pluginul fără repornire. O instalare mai veche de 1.1.0 se actualizează la fel,
păstrând setările și sesiunile netrimise. Mai mult ajutor:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (în engleză).

## Întrebări frecvente

**Cum urmăresc timpul de joc pe un PS3 cu HEN sau CFW?**
Instalează `gowithme.club_v<version>.pkg`, deschide-l și leagă consola cu codul afișat.
Sesiunile, orele și trofeele apar apoi în profilul tău.

**Am nevoie de un cont PSN?**
Nu. Trofeele sunt citite din profilul de pe consolă.

**Sincronizează trofeele cu PSN?**
Nu. Pluginul citește trofeele din profilul de pe consolă și le trimite pe
gowithme.club, nu în PSN.

**Funcționează cu PS3HEN?**
Da. A fost testat pe 4.92 HFW cu PS3HEN 3.5.0. Pe CFW funcționează la fel.

**Pornește singur?**
Da. La legare, pluginul se adaugă în `/dev_hdd0/autoexec.bat`, pe care webMAN
îl rulează la pornire; celelalte linii din fișier rămân neschimbate. Pe HEN,
pluginul pornește după ce activezi HEN.

**S-a instalat? Rulează?**
Deschide din nou **gowithme.club** din coloana Joc (Game): îți arată dacă
pluginul rulează și dacă consola e legată.

**Funcționează offline?**
Da. Rapoartele așteaptă pe HDD și se trimit de îndată ce consola e online.

**Poate număra timpul de joc dinainte de instalare?**
Nu. Consola PS3 nu păstrează un istoric al timpului de joc, așa că se numără
doar jocurile jucate cât timp rulează pluginul.

**Ce trimite?**
Title ID-ul și numele jocului, când a început și s-a terminat fiecare sesiune
și cât a durat, trofeele deblocate cu momentul obținerii, numele profilului de
pe consolă, versiunea de firmware, de HEN sau de Cobra, versiunea pluginului,
numele consolei și un identificator anonim al consolei: un hash al PSID-ului
ei. PSID-ul propriu-zis nu se trimite niciodată, iar IDPS-ul nu este citit.
Până la legarea consolei nu se trimite nimic în afară de cererea unui cod.

**Cum îl dezinstalez?**
Deschide **gowithme.club**, apasă △ pentru Help, apoi △ **Remove the plugin**.
Linia pluginului dispare din `autoexec.bat`; restul fișierului rămâne. Dacă
XMB-ul nu pornește după repornire, vezi
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (în engleză).

## Compilare din cod sursă

Atât pluginul, cât și programul de instalare se compilează cu Cell SDK 4.75 de
la Sony: cu PSL1GHT, un toolchain open-source, nu se poate compila un PRX.
SDK-ul este proprietar și nu este inclus.

```bash
make test-host       # teste pe computer, fără consolă
make vm              # mașină virtuală x86_64 cu Cell SDK din sdk/cell
make signing-tools   # scetool, compilat din sursă
make sprx            # pluginul
make pkg             # programul de instalare, cu pluginul inclus
```

Mașina de compilare, semnarea și măsurătorile de pe consolă:
[docs/DEVELOPMENT.md](../DEVELOPMENT.md) (în engleză).

## Alte platforme

- **Console modate:** [PS5 playtime tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch playtime tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Conturi oficiale:** PlayStation · Steam · Xbox · Nintendo · Discord, pe [gowithme.club](https://gowithme.club)

## Asistență

[Asistență pe Telegram](https://t.me/gowithme_club_support) ·
[Issues pe GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
orice pull request e binevenit.

## Licență

[MIT](../../LICENSE).

Homebrew neoficial, fără legătură cu Sony Interactive Entertainment și neaprobat
de aceasta. PlayStation și PS3 sunt mărci comerciale ale proprietarilor lor.
