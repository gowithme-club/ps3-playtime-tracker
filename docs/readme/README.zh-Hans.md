<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker。gowithme.club：一份个人资料，记录全部游戏历程，涵盖已越狱或装有自制系统的PS5、PS3和Switch主机，以及PlayStation、Steam、Xbox和Nintendo官方账号" width="100%"></a>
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
  <b>简体中文</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="运行HEN或CFW的PS3" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT许可证" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

一款开源的自制游戏时长追踪器，适用于装有PS3HEN或自制系统（CFW）的PS3。它会记录游戏时长、游玩记录、游玩小时数和奖杯，并同步到你在[gowithme.club](https://gowithme.club)上的个人资料。无需PSN账号。只需一个安装包即可完成安装，并通过二维码关联主机。

**运行要求**：已安装webMAN的PS3（运行CFW，或运行HFW并使用PS3HEN），以及一个免费的gowithme.club账号。<br>
**测试环境**：4.86–4.93 HFW搭配PS3HEN 3.0.3–3.6.0，CFW搭配Cobra 8.2–8.5。

<p align="center">
  <img src="../../.github/assets/profile.png" alt="gowithme.club个人资料中的PS3游戏：共128小时游戏时长，以及每款游戏的游玩时长" width="100%">
</p>

## 功能

- 每次游玩的开始时间、结束时间和时长，支持光盘、硬盘和PSN游戏。
- 直接从主机上的用户数据读取奖杯，无需PSN。
- 个人资料上实时显示“正在游玩”状态；XMB会显示你玩了多长时间。
- 记录在硬盘上排队等待发送，离线或断电也不会丢失；游戏中途关机而中断的游玩记录也会保留。
- 随主机启动，在后台运行。
- 通知和安装程序支持19种语言，跟随主机的语言设置。

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="同一份个人资料的PS3统计数据：游玩时长、游戏数、奖杯和白金奖杯、活动日历、个人纪录和每月游玩时长" width="100%">
</p>

## 安装

1. 从[最新版本](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)下载`gowithme.club_v<version>.pkg`，放在U盘根目录或`/dev_hdd0/packages`中，然后用“游戏”栏中的**Package Manager**安装。
2. 在“网络”栏中打开**gowithme.club**，选择**关联这台PS3**。安装程序会安装插件，并显示六位验证码和二维码。
3. 用手机扫描二维码，或在[gowithme.club/ps3](https://gowithme.club/ps3)输入验证码。使用Google、Telegram或Discord登录；首次登录时会自动创建新账号。插件会立即启动，无需重启。

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="主机上的安装程序：“Link this console”、六位验证码和二维码" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="关联后的安装程序：“Console linked”和个人资料的二维码" width="49%">
</p>

无需FTP，也无需编写配置文件。更新时，打开**gowithme.club**，在它提示有新版本时选择**更新**即可，无需重启。1.3.0之前的版本需要手动更新：将新版`gowithme.club_v<version>.pkg`覆盖安装在旧版上并打开。设置和未发送的游玩记录都会保留。更多帮助：[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英文）。

## 常见问题

**如何在运行HEN或CFW的PS3上记录游戏时长？**
安装`gowithme.club_v<version>.pkg`并打开，用它显示的验证码关联主机。之后，游玩记录、游玩时长和奖杯就会显示在你的个人资料上。

**需要PSN账号吗？**
不需要。奖杯直接从主机上的用户数据读取。

**它会把奖杯同步到PSN吗？**
不会。它从主机上的用户数据读取奖杯，并发送到gowithme.club，而不是PSN。

**支持PS3HEN吗？**
支持。已在4.86–4.93 HFW搭配PS3HEN 3.0.3–3.6.0上测试。CFW同样可用。

**会自动启动吗？**
会。关联时，插件会被添加到`/dev_hdd0/autoexec.bat`，webMAN会在开机时运行该文件；文件中的其他行保持不变。使用HEN时，插件会在HEN启用后启动。

**安装成功了吗？正在运行吗？**
在“网络”栏中再次打开**gowithme.club**：它会显示插件是否在运行，以及主机是否已关联。

**几个人共用一台PS3，会有问题吗？**
不会。主机上的每个用户分别关联，各自拥有独立的统计数据：以该用户身份打开**gowithme.club**，然后在[gowithme.club/ps3](https://gowithme.club/ps3)输入其验证码。

**离线时能用吗？**
能。记录会保存在硬盘上等待发送，主机联网后再发出。

**能统计安装之前的游戏时长吗？**
不能。PS3不保存游戏时长历史，因此只会统计插件运行期间玩过的游戏。

**会发送哪些数据？**
游戏的Title ID和名称、每次游玩的开始时间、结束时间和时长、已解锁的奖杯及其解锁时间、主机用户名、固件版本、HEN或Cobra版本、插件版本、主机名称，以及匿名的主机标识符（PSID的哈希值）。PSID本身绝不会被发送，IDPS也不会被读取。主机关联之前，除了获取验证码的请求，不会发送任何数据。

**如何卸载？**
打开**gowithme.club**，按R1进入“设置”，再选择**卸载追踪器**。插件对应的行会从`autoexec.bat`中删除，文件其余内容保持不变。如需解除主机关联，请前往gowithme.club的设置，断开这台主机的连接。如果重启后XMB无法启动，请参阅[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英文）。

## 从源码构建

插件和安装程序都使用Sony的Cell SDK 4.75构建：开源的PSL1GHT工具链无法构建PRX。该SDK为专有软件，不随项目提供。

```bash
make test-host       # 在电脑上运行测试，无需主机
make vm              # 使用sdk/cell中Cell SDK的x86_64虚拟机
make signing-tools   # scetool，从源码构建
make sprx            # 插件
make pkg             # 内含插件的安装程序
```

## 其他平台

- **已越狱或装有自制系统的主机**：[PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **官方账号**：PlayStation · Steam · Xbox · Nintendo · Discord，可在[gowithme.club](https://gowithme.club)上关联

## 支持

[Telegram支持](https://t.me/gowithme_club_support) · [GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) · 欢迎提交Pull Request。

## 许可证

[MIT](../../LICENSE).

非官方自制软件，与Sony Interactive Entertainment无关联，也未获得其认可。PlayStation和PS3是其各自所有者的商标。
