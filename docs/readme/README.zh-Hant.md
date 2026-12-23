<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker。gowithme.club：一份個人檔案，記錄所有遊戲歷程，來源包括已越獄或改機的PS5、PS3和Switch主機，以及PlayStation、Steam、Xbox和Nintendo官方帳號" width="100%"></a>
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
  <b>繁體中文</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="使用HEN或CFW的PS3" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT授權條款" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

開源的自製遊玩時間追蹤器，適用於使用PS3HEN或自製韌體（CFW）的PS3。它會記錄遊玩時間、每次遊玩紀錄、遊玩時數和獎盃，並同步至你在[gowithme.club](https://gowithme.club)的個人檔案。不需要PSN帳號。只要一個安裝套件即可完成設定，並透過QR碼連結主機。

**需求**：已安裝webMAN、使用CFW（或HFW搭配PS3HEN）的PS3，以及免費的gowithme.club帳號。<br>
**測試環境**：4.86–4.93 HFW搭配PS3HEN 3.0.3–3.6.0，CFW搭配Cobra 8.2–8.5。

<p align="center">
  <img src="../../.github/assets/profile.png" alt="顯示PS3遊戲的gowithme.club個人檔案：總遊玩時間128小時，以及每款遊戲的遊玩時數" width="100%">
</p>

## 功能

- 每次遊玩的開始時間、結束時間和時長，支援光碟、硬碟和PSN遊戲。
- 從主機上的使用者資料讀取獎盃，不需透過PSN。
- 個人檔案上會即時顯示「正在遊玩」狀態；XMB會顯示你玩了多久。
- 紀錄會在硬碟上排隊等候傳送，離線或關機也不會遺失；遊戲中途關閉主機而中斷的遊玩紀錄也會保留。
- 隨主機啟動，在背景執行。
- 通知和安裝程式支援19種語言，跟隨主機的語言設定。

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="同一份個人檔案的PS3統計資料：時數、遊戲數、獎盃和白金獎盃、活動日曆、個人紀錄，以及每月時數" width="100%">
</p>

## 安裝

1. 從[最新版本](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)下載`gowithme.club_v<version>.pkg`，再透過「遊戲」欄的**Package Manager**，從USB隨身碟的根目錄或`/dev_hdd0/packages`安裝。
2. 在「網路」欄開啟**gowithme.club**，選擇**連結這台PS3**。安裝程式會安裝插件，並顯示6位數驗證碼和QR碼。
3. 用手機掃描QR碼，或在[gowithme.club/ps3](https://gowithme.club/ps3)輸入驗證碼。使用Google、Telegram或Discord登入；首次登入時會自動建立新帳號。插件會立即啟動，不需重新開機。

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="主機上的安裝程式：「Link this console」、6位數驗證碼和QR碼" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="連結後的安裝程式：「Console linked」和個人檔案的QR碼" width="49%">
</p>

不需要FTP，也不用編寫設定檔。若要更新，開啟**gowithme.club**，在它提示有新版本時選擇**更新**即可，不需重新開機。1.3.0之前的版本需要手動更新：將新的`gowithme.club_v<version>.pkg`覆蓋安裝在舊版上並開啟。設定和尚未傳送的遊玩紀錄都會保留。更多說明：[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英文）。

## 常見問題

**如何在使用HEN或CFW的PS3上記錄遊玩時間？**
安裝`gowithme.club_v<version>.pkg`並開啟，再用它顯示的驗證碼連結主機。之後遊玩紀錄、時數和獎盃就會顯示在你的個人檔案上。

**需要PSN帳號嗎？**
不需要。獎盃是從主機上的使用者資料讀取的。

**會將獎盃同步至PSN嗎？**
不會。它從主機上的使用者資料讀取獎盃，並傳送至gowithme.club，而不是PSN。

**支援PS3HEN嗎？**
支援。已在4.86–4.93 HFW搭配PS3HEN 3.0.3–3.6.0上測試。CFW也一樣可用。

**會自動啟動嗎？**
會。連結時會將插件加入`/dev_hdd0/autoexec.bat`，webMAN會在開機時執行這個檔案；檔案中的其他內容保持不變。使用HEN時，插件會在啟用HEN後啟動。

**安裝成功了嗎？正在執行嗎？**
在「網路」欄再次開啟**gowithme.club**：它會顯示插件是否正在執行，以及主機是否已連結。

**多人共用一台PS3，會有問題嗎？**
不會。主機上的每位使用者分別連結，各自擁有統計資料：以該使用者身分開啟**gowithme.club**，再到[gowithme.club/ps3](https://gowithme.club/ps3)輸入其驗證碼。

**可以離線使用嗎？**
可以。紀錄會暫存在硬碟上，主機連上網路後再傳送。

**能計算安裝前的遊玩時間嗎？**
不能。PS3不會保存遊玩時間紀錄，因此只會計算插件執行期間玩的遊戲。

**會傳送哪些資料？**
遊戲的Title ID和名稱、每次遊玩的開始與結束時間及時長、已解鎖的獎盃及其解鎖時間、主機使用者名稱、韌體、HEN或Cobra版本、插件版本、主機名稱，以及匿名的主機識別碼（PSID的雜湊值）。PSID本身絕不會傳送，也不會讀取IDPS。主機連結前，除了請求驗證碼之外，不會傳送任何資料。

**如何移除？**
開啟**gowithme.club**，按R1進入「設定」，再選擇**移除追蹤器**。`autoexec.bat`中屬於插件的那一行會被移除，檔案的其他內容保持不變。若要取消連結主機，請前往gowithme.club的設定，中斷與這台主機的連結。若重新開機後XMB無法啟動，請參閱[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英文）。

## 從原始碼建置

插件和安裝程式都需使用Sony的Cell SDK 4.75建置：開源的PSL1GHT工具鏈無法建置PRX。這個SDK屬於專有軟體，不包含在本專案中。

```bash
make test-host       # 在電腦上執行的測試，不需要主機
make vm              # 使用sdk/cell中Cell SDK的x86_64虛擬機
make signing-tools   # scetool，從原始碼建置
make sprx            # 插件
make pkg             # 內含插件的安裝程式
```

## 其他平台

- **已越獄或改機的主機**：[PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **官方帳號**：PlayStation · Steam · Xbox · Nintendo · Discord，請在[gowithme.club](https://gowithme.club)上連結

## 支援

[Telegram支援](https://t.me/gowithme_club_support) · [GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) · 歡迎提交Pull Request。

## 授權條款

[MIT](../../LICENSE).

非官方自製軟體，與Sony Interactive Entertainment無關，亦未獲其認可。PlayStation和PS3為其各自所有者的商標。
