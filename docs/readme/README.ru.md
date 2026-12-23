<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="Трекер игрового времени для PS3. gowithme.club: вся игровая история в одном профиле — прошитые PS5, PS3 и Switch и официальные аккаунты PlayStation, Steam, Xbox и Nintendo" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <b>Русский</b> ·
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
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Последний релиз" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 с HEN или CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Лицензия MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# Время в играх и трофеи на прошитой PS3

Программа с открытым кодом для прошитой PS3 — с PS3HEN или CFW: считает,
сколько часов наиграно, сессии и трофеи и отправляет их в ваш профиль на
[gowithme.club](https://gowithme.club). Аккаунт PSN не нужен. Ставится одним
пакетом-установщиком, который сам всё настраивает и привязывает консоль по
QR-коду.

**Нужно:** PS3 с CFW или с HFW и PS3HEN, установленный webMAN и бесплатный аккаунт gowithme.club.<br>
**Проверено:** 4.86–4.93 HFW с PS3HEN 3.0.3–3.6.0, CFW с Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.ru.png" alt="Профиль на gowithme.club с играми PS3: 128 часов и время в каждой игре" width="100%">
</p>

## Возможности

- Каждая сессия с началом, концом и длительностью — для игр с диска, HDD и из PSN.
- Трофеи из профиля на консоли, без PSN.
- Статус «сейчас играет» в профиле; при выходе из игры XMB покажет, сколько вы играли.
- Очередь отчётов лежит на HDD и переживает офлайн и выключение консоли; сессия, оборванная выключением посреди игры, сохраняется.
- Стартует вместе с консолью и работает в фоне.
- Уведомления и установщик на 19 языках — на языке консоли.

<p align="center">
  <img src="../../.github/assets/profile-stats.ru.png" alt="Статистика того же профиля по PS3: часы, игры, трофеи и платины, календарь активности, рекорды и часы по месяцам" width="100%">
</p>

## Установка

1. Скачайте `gowithme.club_v<версия>.pkg` из
   [последнего релиза](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   и установите его через **Package Manager** в разделе «Игра» — с корня
   флешки или из `/dev_hdd0/packages`.
2. Откройте **gowithme.club** в разделе «Сеть» и выберите **«Привязать PS3»**.
   Установщик поставит плагин и покажет шестизначный код с QR-кодом.
3. Отсканируйте QR-код телефоном или введите код на
   [gowithme.club/ps3](https://gowithme.club/ps3). Войдите через Google,
   Telegram или Discord; аккаунт создастся при первом входе. Плагин запустится
   сразу, без перезагрузки.

<p align="center">
  <img src="../../.github/assets/installer-pairing.ru.png" alt="Установщик на консоли: «Привяжите консоль», шестизначный код и QR-код" width="49%">
  <img src="../../.github/assets/installer-linked.ru.png" alt="Установщик после привязки: «Консоль привязана» и QR-код профиля" width="49%">
</p>

Ни FTP, ни конфига. Для обновления откройте **gowithme.club** и выберите
**«Обновить»**, когда он предложит новую версию; перезагрузка не нужна. Версии до
1.3.0 обновляются вручную: установите новый `gowithme.club_v<версия>.pkg` поверх
старого и откройте его. Настройки и неотправленные сессии сохранятся.
Если что-то не так — [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (на английском).

## Вопросы

**Как считать игровое время на PS3 с HEN или CFW?**
Установите `gowithme.club_v<версия>.pkg`, откройте его и привяжите консоль кодом с
экрана. Сессии, часы и трофеи появятся в профиле.

**Нужен ли аккаунт PSN?**
Нет. Трофеи читаются из профиля на консоли.

**Трофеи синхронизируются с PSN?**
Нет. Трофеи читаются из профиля на консоли и отправляются в gowithme.club, а не
в PSN.

**Работает с PS3HEN?**
Да. Проверено на 4.86–4.93 HFW с PS3HEN 3.0.3–3.6.0. На CFW работает так же.

**Запускается сам?**
Да. При привязке плагин прописывается в `/dev_hdd0/autoexec.bat`, который
webMAN выполняет при загрузке; остальные строки файла остаются как были.
На HEN плагин стартует, когда HEN включён.

**Установилось ли? Работает ли?**
Снова откройте **gowithme.club** в разделе «Сеть»: он покажет, работает ли
плагин и привязана ли консоль.

**PS3 общая на несколько человек. Это проблема?**
Нет. Каждый профиль консоли привязывается отдельно и получает свою статистику:
откройте **gowithme.club** под нужным профилем и введите его код на
[gowithme.club/ps3](https://gowithme.club/ps3).

**Работает без интернета?**
Да. Отчёты ждут на HDD и уходят, когда консоль выйдет в сеть.

**Посчитает время, сыгранное до установки?**
Нет. PS3 не хранит историю игрового времени, поэтому учитываются только игры,
запущенные при работающем плагине.

**Что он отправляет?**
Title ID и название игры, начало, конец и длительность каждой сессии, выбитые
трофеи с их временем, имя профиля консоли, версии прошивки, HEN или Cobra и
самого плагина, имя консоли, а также анонимный идентификатор консоли — хеш её
PSID. Сам PSID не отправляется, IDPS плагин не читает. Пока консоль не
привязана, уходит только запрос кода.

**Как удалить?**
Откройте **gowithme.club**, нажмите R1 «Настройки», затем выберите **«Удалить трекер»**.
Его строка уйдёт из `autoexec.bat`, остальное в файле останется. Чтобы отвязать
консоль, отключите её в настройках gowithme.club. Если после перезагрузки XMB не
запускается — [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (на английском).

## Сборка из исходников

Плагин и установщик собираются Cell SDK 4.75 от Sony: открытый тулчейн
PSL1GHT не умеет собирать PRX. SDK проприетарный и в репозиторий не входит.

```bash
make test-host       # тесты на компьютере, консоль не нужна
make vm              # x86_64-виртуалка с Cell SDK из sdk/cell
make signing-tools   # scetool, собранный из исходников
make sprx            # плагин
make pkg             # установщик с плагином внутри
```

## Другие платформы

- **Прошитые консоли:** [трекер для PS5](https://github.com/gowithme-club/ps5-playtime-tracker) · [трекер для Switch](https://github.com/gowithme-club/switch-playtime-tracker)
- **Официальные аккаунты:** PlayStation · Steam · Xbox · Nintendo · Discord — на [gowithme.club](https://gowithme.club)

## Поддержка

[Поддержка в Telegram](https://t.me/gowithme_club_support) ·
[issues на GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
пулреквесты приветствуются.

## Лицензия

[MIT](../../LICENSE).

Неофициальный homebrew, не связан с Sony Interactive Entertainment и не одобрен
ею. PlayStation и PS3 — товарные знаки своих владельцев.
