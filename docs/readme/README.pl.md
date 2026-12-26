<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: cała historia gier w jednym profilu, z przerobionych konsol PS5, PS3 i Switch oraz z oficjalnych kont PlayStation, Steam, Xbox i Nintendo" width="100%"></a>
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
  <b>Polski</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Najnowsze wydanie" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 z HEN lub CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licencja MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Otwartoźródłowy tracker czasu gry typu homebrew dla PS3 z PS3HEN lub custom
firmware. Zapisuje czas gry, sesje, przegrane godziny i trofea i synchronizuje
je z profilem na [gowithme.club](https://gowithme.club). Konto PSN nie jest
potrzebne. Jeden pakiet instalacyjny wszystko konfiguruje i łączy konsolę przez
kod QR.

**Wymagania:** PS3 z CFW albo z HFW i PS3HEN, z zainstalowanym webMAN, oraz darmowe konto na gowithme.club.<br>
**Przetestowano:** 4.86–4.93 HFW z PS3HEN 3.0.3–3.6.0, CFW z Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Profil na gowithme.club z grami na PS3: 128 godzin gry i przegrane godziny w każdej grze" width="100%">
</p>

## Funkcje

- Każda sesja gry z godziną rozpoczęcia, zakończenia i czasem trwania, dla gier z płyt, z HDD i z PSN.
- Trofea odczytywane z profilu na konsoli, bez PSN.
- Status „gra teraz” na żywo w profilu; XMB pokazuje, ile trwała gra.
- Raporty czekają w kolejce na HDD i przetrwają brak internetu lub wyłączenie konsoli; sesja przerwana wyłączeniem konsoli w trakcie gry zostaje zachowana.
- Uruchamia się razem z konsolą i działa w tle.
- Powiadomienia i instalator w 19 językach, zgodnie z językiem konsoli.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Statystyki tego samego profilu dla PS3: godziny, gry, trofea i platyny, kalendarz aktywności, rekordy i godziny w poszczególnych miesiącach" width="100%">
</p>

## Instalacja

1. Pobierz `gowithme.club_v<version>.pkg` z
   [najnowszego wydania](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   i zainstaluj go przez **Package Manager** w kolumnie Gra, z katalogu głównego
   pendrive'a albo z `/dev_hdd0/packages`.
2. Otwórz **gowithme.club** w kolumnie Sieć i wybierz **Połącz konsolę PS3**.
   Instalator zainstaluje wtyczkę i pokaże sześciocyfrowy kod z kodem QR.
3. Zeskanuj kod QR telefonem albo wpisz kod na
   [gowithme.club/ps3](https://gowithme.club/ps3). Zaloguj się przez Google,
   Telegram lub Discord; przy pierwszym logowaniu powstanie nowe konto. Wtyczka
   uruchomi się od razu, bez restartu.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Instalator na konsoli: Link this console, sześciocyfrowy kod i kod QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Instalator po połączeniu: skyrunner i kod QR profilu" width="49%">
</p>

Bez FTP i bez pisania pliku konfiguracyjnego. Aby zaktualizować, otwórz
**gowithme.club** i wybierz **Zaktualizuj**, gdy zaproponuje nową wersję, a
potem uruchom ponownie konsolę. Wersje starsze niż 1.3.0 aktualizuje się
ręcznie: zainstaluj nowy `gowithme.club_v<version>.pkg` na starym i otwórz go.
Ustawienia i niewysłane sesje zostaną zachowane. Więcej pomocy:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (po angielsku).

## Najczęstsze pytania

**Jak śledzić czas gry na PS3 z HEN lub CFW?**
Zainstaluj `gowithme.club_v<version>.pkg`, otwórz go i połącz konsolę kodem, który pokaże.
Sesje, godziny i trofea pojawią się wtedy w profilu.

**Czy potrzebuję konta PSN?**
Nie. Trofea są odczytywane z profilu na konsoli.

**Czy synchronizuje trofea z PSN?**
Nie. Odczytuje trofea z profilu na konsoli i wysyła je na gowithme.club, a nie
do PSN.

**Czy działa z PS3HEN?**
Tak. Przetestowano go na 4.86–4.93 HFW z PS3HEN 3.0.3–3.6.0. Z CFW działa tak samo.

**Czy uruchamia się sam?**
Tak. Połączenie konsoli dodaje wtyczkę do pliku `/dev_hdd0/autoexec.bat`, który
webMAN uruchamia przy starcie systemu; pozostałe wiersze tego pliku zostają bez
zmian.
Na HEN wtyczka uruchamia się po włączeniu HEN.

**Czy został zainstalowany? Czy działa?**
Otwórz ponownie **gowithme.club** w kolumnie Sieć: pokaże, czy wtyczka działa
i czy konsola jest połączona.

**Kilka osób korzysta z jednej konsoli PS3. Czy to problem?**
Nie. Każdy profil konsoli łączy się osobno i ma własne statystyki: otwórz
**gowithme.club** na danym profilu i wpisz jego kod na
[gowithme.club/ps3](https://gowithme.club/ps3).

**Czy działa offline?**
Tak. Raporty czekają na HDD i zostają wysłane, gdy konsola połączy się
z internetem.

**Czy liczy czas gry sprzed instalacji?**
Nie. PS3 nie przechowuje historii czasu gry, więc liczone są tylko gry, w które
grano przy działającej wtyczce.

**Co jest wysyłane?**
Title ID i nazwa gry, czas rozpoczęcia, zakończenia i trwania każdej sesji,
odblokowane trofea z czasem ich zdobycia, nazwa profilu konsoli, wersja
oprogramowania systemowego, HEN lub Cobra, wersja wtyczki, nazwa konsoli
i anonimowy identyfikator konsoli, czyli hash jej PSID. Sam PSID nigdy nie jest
wysyłany, a IDPS nie jest odczytywany. Dopóki konsola nie jest połączona,
wysyłana jest tylko prośba o kod.

**Jak go usunąć?**
Otwórz **gowithme.club**, naciśnij R1, aby otworzyć Ustawienia, a potem wybierz
**Usuń tracker**. Wiersz wtyczki znika z `autoexec.bat`; reszta pliku zostaje
bez zmian. Konsolę odłączysz w ustawieniach konta na gowithme.club. Jeśli po
restarcie XMB się nie uruchamia, zajrzyj do
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (po angielsku).

## Kompilacja ze źródeł

Wtyczkę i instalator kompiluje się za pomocą Cell SDK 4.75 od Sony: otwarty
toolchain PSL1GHT nie potrafi zbudować pliku PRX. SDK jest własnościowe i nie
jest dołączone.

```bash
make test-host       # testy na hoście, konsola niepotrzebna
make vm              # maszyna wirtualna x86_64 z Cell SDK z sdk/cell
make signing-tools   # scetool, budowany ze źródeł
make sprx            # wtyczka
make pkg             # instalator z wtyczką w środku
```

## Inne platformy

- **Przerobione konsole:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Oficjalne konta:** PlayStation · Steam · Xbox · Nintendo · Discord, na [gowithme.club](https://gowithme.club)

## Pomoc

[Pomoc na Telegramie](https://t.me/gowithme_club_support) ·
[Zgłoszenia na GitHubie](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requesty są mile widziane.

## Licencja

[MIT](../../LICENSE).

Nieoficjalne homebrew, niepowiązane z Sony Interactive Entertainment ani przez
nią niezatwierdzone. PlayStation i PS3 są znakami towarowymi odpowiednich
właścicieli.
