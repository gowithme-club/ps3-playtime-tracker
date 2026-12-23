<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: уся ігрова історія в одному профілі — з модифікованих консолей PS5, PS3 і Switch та офіційних акаунтів PlayStation, Steam, Xbox і Nintendo" width="100%"></a>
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
  <a href="README.ro.md" lang="ro">Română</a> ·
  <a href="README.th.md" lang="th">ไทย</a> ·
  <a href="README.vi.md" lang="vi">Tiếng Việt</a> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <b>Українська</b> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Остання версія" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 з HEN або CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Ліцензія MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Homebrew-трекер часу гри з відкритим вихідним кодом для PS3 з PS3HEN або
кастомною прошивкою. Він записує час гри, ігрові сесії, зіграні години
й трофеї та синхронізує їх із вашим профілем на
[gowithme.club](https://gowithme.club). Акаунт PSN не потрібен. Один
пакет-інсталятор усе налаштовує й прив’язує консоль за QR-кодом.

**Що потрібно:** PS3 на CFW або на HFW з PS3HEN, зі встановленим webMAN, і безкоштовний акаунт на gowithme.club.<br>
**Перевірено на:** 4.86–4.93 HFW з PS3HEN 3.0.3–3.6.0, CFW з Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Профіль на gowithme.club з іграми для PS3: 128 годин гри та кількість годин у кожній грі" width="100%">
</p>

## Можливості

- Кожна ігрова сесія з часом початку, завершення й тривалістю — для ігор
  з диска, HDD і PSN.
- Трофеї зчитуються з профілю на консолі, без PSN.
- Статус «грає зараз» у вашому профілі в реальному часі; XMB показує, скільки
  ви грали.
- Звіти чекають у черзі на HDD і не губляться ні без мережі, ні після
  вимкнення; сесію, яку обірвало вимкнення консолі посеред гри, буде збережено.
- Запускається разом із консоллю й працює у фоні.
- Сповіщення та інсталятор 19 мовами, відповідно до мови консолі.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Статистика того самого профілю для PS3: години, ігри, трофеї й платини, календар активності, рекорди та години за місяцями" width="100%">
</p>

## Встановлення

1. Завантажте `gowithme.club_v<version>.pkg` з
   [останнього релізу](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   і встановіть його через **Package Manager** у стовпці «Гра» (Game) — з
   кореня USB-флешки або з `/dev_hdd0/packages`.
2. Відкрийте **gowithme.club** у стовпці «Мережа» й виберіть **Link this PS3**.
   Інсталятор встановить плагін і покаже шестизначний код і QR-код.
3. Відскануйте QR-код телефоном або введіть код на
   [gowithme.club/ps3](https://gowithme.club/ps3). Увійдіть через Google,
   Telegram або Discord; під час першого входу буде створено новий акаунт.
   Плагін запуститься одразу, без перезавантаження.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Інсталятор на консолі: «Link this console», шестизначний код і QR-код" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Інсталятор після прив’язки: «Console linked» і QR-код профілю" width="49%">
</p>

Ні FTP, ні файлу конфігурації не потрібно. Щоб оновити, відкрийте
**gowithme.club** і виберіть **Update**, коли він запропонує нову версію;
перезавантаження не потрібне. Версії до 1.3.0 оновлюються вручну: встановіть
новий `gowithme.club_v<version>.pkg` поверх старого й відкрийте його.
Налаштування та ненадіслані сесії збережуться. Додаткова допомога:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (англійською).

## Часті запитання

**Як відстежувати час гри на PS3 з HEN або CFW?**
Встановіть `gowithme.club_v<version>.pkg`, відкрийте його й прив’яжіть консоль кодом,
який він покаже. Після цього сесії, години й трофеї з’являться у вашому
профілі.

**Чи потрібен акаунт PSN?**
Ні. Трофеї зчитуються з профілю на консолі.

**Чи синхронізує він трофеї з PSN?**
Ні. Він зчитує трофеї з профілю на консолі й надсилає їх на gowithme.club,
а не в PSN.

**Чи працює він із PS3HEN?**
Так. Його перевірено на 4.86–4.93 HFW з PS3HEN 3.0.3–3.6.0. З CFW він працює так само.

**Чи запускається він сам?**
Так. Під час прив’язки плагін додається до `/dev_hdd0/autoexec.bat`, який
webMAN виконує під час завантаження консолі; інші рядки цього файлу
залишаються як є. На HEN плагін запускається, щойно HEN увімкнено.

**Чи встановився він? Чи працює?**
Знову відкрийте **gowithme.club** у стовпці «Мережа»: там видно, чи працює плагін
і чи прив’язана консоль.

**Однією PS3 користуються кілька людей. Це проблема?**
Ні. Кожен профіль консолі прив’язується окремо й має власну статистику:
відкрийте **gowithme.club** під потрібним профілем і введіть його код на
[gowithme.club/ps3](https://gowithme.club/ps3).

**Чи працює він без інтернету?**
Так. Звіти чекають на HDD і надсилаються, щойно консоль з’явиться в мережі.

**Чи може він врахувати час гри до встановлення?**
Ні. PS3 не зберігає історію часу гри, тому враховуються лише ігри, у які ви
грали із запущеним плагіном.

**Що він надсилає?**
Title ID і назву гри, час початку й завершення кожної сесії та її тривалість,
здобуті трофеї з часом їх отримання, ім’я профілю консолі, версію прошивки,
HEN або Cobra, версію плагіна, назву консолі й анонімний ідентифікатор
консолі — хеш її PSID. Сам PSID ніколи не надсилається, а IDPS не
зчитується. Поки консоль не прив’язано, надсилається лише запит коду.

**Як його видалити?**
Відкрийте **gowithme.club**, натисніть R1, щоб відкрити Settings, а потім виберіть
**Remove the tracker**. Його рядок зникне з `autoexec.bat`; решта файлу
залишиться. Щоб відв’язати консоль, відключіть її в налаштуваннях на
gowithme.club. Якщо після перезавантаження XMB не запускається, див.
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (англійською).

## Збірка з вихідного коду

І плагін, і інсталятор збираються за допомогою Cell SDK 4.75 від Sony:
відкритий тулчейн PSL1GHT не вміє збирати PRX. SDK пропрієтарний і не
входить до складу проєкту.

```bash
make test-host       # тести на хості, консоль не потрібна
make vm              # віртуальна машина x86_64 з Cell SDK із sdk/cell
make signing-tools   # scetool, зібраний з вихідного коду
make sprx            # плагін
make pkg             # інсталятор із плагіном усередині
```

## Інші платформи

- **Модифіковані консолі:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Офіційні акаунти:** PlayStation · Steam · Xbox · Nintendo · Discord — на [gowithme.club](https://gowithme.club)

## Підтримка

[Підтримка в Telegram](https://t.me/gowithme_club_support) ·
[Issues на GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
пул-реквести вітаються.

## Ліцензія

[MIT](../../LICENSE).

Неофіційний homebrew, не пов’язаний із Sony Interactive Entertainment і не
схвалений нею. PlayStation і PS3 — торговельні марки відповідних власників.
