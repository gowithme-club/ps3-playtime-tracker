<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: deine ganze Gaming-Geschichte in einem Profil, von gemoddeten PS5-, PS3- und Switch-Konsolen sowie offiziellen PlayStation-, Steam-, Xbox- und Nintendo-Konten" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <b>Deutsch</b> ·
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
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Neueste Version" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 mit HEN oder CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-Lizenz" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Ein quelloffener Homebrew-Spielzeit-Tracker für eine PS3 mit PS3HEN oder Custom
Firmware. Er erfasst Spielzeit, Spielsitzungen, gespielte Stunden und Trophäen
und synchronisiert sie mit Ihrem Profil auf
[gowithme.club](https://gowithme.club). Ein PSN-Konto ist nicht nötig. Ein
einziges Installationspaket richtet alles ein und verknüpft die Konsole per
QR-Code.

**Voraussetzungen:** eine PS3 mit CFW oder mit HFW und PS3HEN, auf der webMAN installiert ist, sowie ein kostenloses Konto bei gowithme.club.<br>
**Getestet auf:** 4.86–4.93 HFW mit PS3HEN 3.0.3–3.6.0, CFW mit Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Ein Profil auf gowithme.club mit seinen PS3-Spielen: 128 Stunden Spielzeit und die gespielten Stunden pro Spiel" width="100%">
</p>

## Funktionen

- Jede Spielsitzung mit Beginn, Ende und Dauer, für Disc-, HDD- und PSN-Spiele.
- Trophäen, gelesen aus dem Profil auf der Konsole, ohne PSN.
- Live-Status „spielt gerade“ in Ihrem Profil; das XMB zeigt an, wie lange Sie gespielt haben.
- Berichte warten auf der HDD in einer Warteschlange und überstehen Offline-Zeiten und das Ausschalten; eine Sitzung, die endet, weil die Konsole mitten im Spiel ausgeschaltet wird, bleibt erhalten.
- Startet mit der Konsole und läuft im Hintergrund.
- Mitteilungen und Installer in 19 Sprachen, passend zur Sprache der Konsole.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Die Statistik desselben Profils für PS3: Stunden, Spiele, Trophäen und Platin-Trophäen, ein Aktivitätskalender, Rekorde und Stunden pro Monat" width="100%">
</p>

## Installation

1. Laden Sie `gowithme.club_v<version>.pkg` aus der
   [neuesten Version](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   herunter und installieren Sie es mit **Package Manager** in der Spalte
   „Spiel“, vom Stammverzeichnis eines USB-Sticks oder aus `/dev_hdd0/packages`.
2. Öffnen Sie **gowithme.club** in der Spalte „Netzwerk“ und wählen Sie
   **Diese PS3 verknüpfen**. Der Installer richtet das Plugin ein und zeigt
   einen sechsstelligen Code mit QR-Code an.
3. Scannen Sie den QR-Code mit Ihrem Smartphone, oder geben Sie den Code auf
   [gowithme.club/ps3](https://gowithme.club/ps3) ein. Melden Sie sich mit
   Google, Telegram oder Discord an; bei der ersten Anmeldung wird ein neues
   Konto erstellt. Das Plugin startet sofort, ohne Neustart der Konsole.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Der Installer auf der Konsole: „Link this console“, ein sechsstelliger Code und ein QR-Code" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Der Installer nach dem Verknüpfen: „skyrunner“ und ein QR-Code des Profils" width="49%">
</p>

Weder FTP noch eine Konfigurationsdatei nötig. Zum Aktualisieren öffnen Sie
**gowithme.club** und wählen **Aktualisieren**, sobald eine neue Version
angeboten wird. Starten Sie danach die Konsole neu. Eine Version vor 1.3.0
aktualisieren Sie manuell: Installieren Sie das neue
`gowithme.club_v<version>.pkg` über das alte und öffnen Sie es. Einstellungen
und noch nicht gesendete Sitzungen bleiben erhalten. Weitere Hilfe:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (auf Englisch).

## Häufige Fragen

**Wie erfasse ich die Spielzeit auf einer PS3 mit HEN oder CFW?**
Installieren Sie `gowithme.club_v<version>.pkg`, öffnen Sie es und verknüpfen Sie die
Konsole mit dem angezeigten Code. Danach erscheinen Sitzungen, Stunden und
Trophäen in Ihrem Profil.

**Brauche ich ein PSN-Konto?**
Nein. Die Trophäen werden aus dem Profil auf der Konsole gelesen.

**Synchronisiert der Tracker Trophäen mit PSN?**
Nein. Er liest die Trophäen aus dem Profil auf der Konsole und sendet sie an
gowithme.club, nicht an PSN.

**Funktioniert der Tracker mit PS3HEN?**
Ja. Er wurde auf 4.86–4.93 HFW mit PS3HEN 3.0.3–3.6.0 getestet. Mit CFW funktioniert er
genauso.

**Startet der Tracker von selbst?**
Ja. Beim Verknüpfen wird das Plugin in die Datei `/dev_hdd0/autoexec.bat`
eingetragen, die webMAN beim Hochfahren ausführt; die übrigen Zeilen der Datei
bleiben unverändert. Unter HEN startet das Plugin, sobald HEN aktiviert ist.

**Ist alles eingerichtet? Läuft der Tracker?**
Öffnen Sie **gowithme.club** in der Spalte „Netzwerk“ erneut: Dort sehen Sie, ob
das Plugin läuft und ob die Konsole verknüpft ist.

**Mehrere Personen teilen sich eine PS3. Ist das ein Problem?**
Nein. Jedes Konsolenprofil wird separat verknüpft und bekommt eigene
Statistiken: Öffnen Sie **gowithme.club** mit dem jeweiligen Profil und geben
Sie dessen Code auf [gowithme.club/ps3](https://gowithme.club/ps3) ein.

**Funktioniert der Tracker offline?**
Ja. Berichte warten auf der HDD und werden gesendet, sobald die Konsole online ist.

**Erfasst der Tracker auch Spielzeit aus der Zeit vor der Installation?**
Nein. Die PS3 speichert keinen Spielzeitverlauf, daher zählen nur Spiele, die
bei laufendem Plugin gespielt wurden.

**Was wird gesendet?**
Die Title-ID und der Name des Spiels, Beginn, Ende und Dauer jeder Sitzung,
freigeschaltete Trophäen mit ihrem Zeitpunkt, der Name des Konsolenprofils, die
Version der Firmware, von HEN oder Cobra, die Version des Plugins, der Name der
Konsole und eine anonyme Konsolenkennung, ein Hash ihrer PSID. Die PSID selbst
wird nie gesendet, und die IDPS wird nicht gelesen. Solange die Konsole nicht
verknüpft ist, wird nur die Anfrage nach einem Code gesendet.

**Wie entferne ich den Tracker?**
Öffnen Sie **gowithme.club**, drücken Sie R1 für „Einstellungen“ und wählen Sie
dann **Tracker entfernen**. Die Zeile des Plugins wird aus `autoexec.bat`
entfernt; der Rest der Datei bleibt erhalten. Um die Verknüpfung der Konsole
aufzuheben, trennen Sie sie in Ihren Einstellungen auf gowithme.club. Wenn das
XMB nach einem Neustart nicht startet, lesen Sie
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (auf Englisch).

## Aus dem Quellcode bauen

Plugin und Installer werden mit Sonys Cell SDK 4.75 gebaut: Die offene
Toolchain PSL1GHT kann keine PRX bauen. Das SDK ist proprietär und nicht
enthalten.

```bash
make test-host       # Host-Tests, keine Konsole nötig
make vm              # x86_64-VM mit dem Cell SDK aus sdk/cell
make signing-tools   # scetool, aus dem Quellcode gebaut
make sprx            # das Plugin
make pkg             # der Installer mit dem Plugin darin
```

## Andere Plattformen

- **Gemoddete Konsolen:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Offizielle Konten:** PlayStation · Steam · Xbox · Nintendo · Discord, auf [gowithme.club](https://gowithme.club)

## Support

[Support über Telegram](https://t.me/gowithme_club_support) ·
[GitHub-Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
Pull-Requests sind willkommen.

## Lizenz

[MIT](../../LICENSE).

Inoffizielle Homebrew-Software, weder mit Sony Interactive Entertainment
verbunden noch von Sony Interactive Entertainment unterstützt. PlayStation und
PS3 sind Marken ihrer jeweiligen Inhaber.
