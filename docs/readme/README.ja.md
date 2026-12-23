<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker。gowithme.club：脱獄・CFW導入済みのPS5、PS3、Switchと、PlayStation、Steam、Xbox、Nintendoの公式アカウントから、すべてのゲーム履歴をひとつのプロフィールに" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <b>日本語</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="最新リリース" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="HENまたはCFWのPS3" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MITライセンス" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

PS3HENまたはカスタムファームウェア（CFW）を導入したPS3向けの、オープンソースのhomebrewプレイ時間トラッカーです。プレイ時間、プレイ履歴、総プレイ時間、トロフィーを記録し、[gowithme.club](https://gowithme.club)のプロフィールに同期します。PSNアカウントは不要です。インストーラーのパッケージひとつでセットアップでき、QRコードで本体をリンクできます。

**必要なもの**：webMANを導入したPS3（CFW、またはHFWとPS3HEN）と、gowithme.clubの無料アカウント。<br>
**動作確認環境**：4.86–4.93 HFWとPS3HEN 3.0.3–3.6.0、CFWとCobra 8.2–8.5。

<p align="center">
  <img src="../../.github/assets/profile.png" alt="PS3のゲームを表示したgowithme.clubのプロフィール：総プレイ時間128時間と、ゲームごとのプレイ時間" width="100%">
</p>

## 機能

- ディスク、HDD、PSNのゲームについて、1回ごとのプレイの開始・終了時刻と長さ。
- 本体のユーザーから読み取るトロフィー（PSN不要）。
- プロフィールに「プレイ中」をリアルタイムで表示し、XMBにはプレイした時間を表示。
- 送信待ちの記録はHDDに保存され、オフラインや電源オフでも消えません。ゲーム中に電源を切って途切れたプレイも残ります。
- 本体の起動とともに起動し、バックグラウンドで動作。
- お知らせとインストーラーは19言語に対応し、本体の言語設定に合わせて表示。

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="同じプロフィールのPS3の統計：プレイ時間、ゲーム数、トロフィーとプラチナトロフィー、アクティビティカレンダー、自己ベスト、月別のプレイ時間" width="100%">
</p>

## インストール

1. [最新リリース](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)から`gowithme.club_v<version>.pkg`をダウンロードし、USBメモリーのルートまたは`/dev_hdd0/packages`から、XMBの「ゲーム」にある**Package Manager**でインストールします。
2. 「ネットワーク」にある**gowithme.club**を開き、**このPS3をリンクする**を選びます。インストーラーがプラグインをインストールし、6桁のコードとQRコードを表示します。
3. スマートフォンでQRコードを読み取るか、[gowithme.club/ps3](https://gowithme.club/ps3)でコードを入力します。Google、Telegram、Discordのいずれかでサインインしてください。初回のサインイン時に新しいアカウントが作成されます。プラグインは再起動なしですぐに起動します。

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="本体上のインストーラー：「Link this console」、6桁のコード、QRコード" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="リンク後のインストーラー：「Console linked」とプロフィールのQRコード" width="49%">
</p>

FTPも設定ファイルの作成も不要です。アップデートするには、**gowithme.club**を開き、新しいバージョンが案内されたら**アップデート**を選びます。再起動は不要です。1.3.0より前のバージョンは手動でアップデートします。新しい`gowithme.club_v<version>.pkg`を古いものに上書きインストールして開いてください。設定と未送信のプレイ履歴は引き継がれます。その他のヘルプ：[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英語）。

## よくある質問

**HENまたはCFWのPS3でプレイ時間を記録するには？**
`gowithme.club_v<version>.pkg`をインストールして開き、表示されるコードで本体をリンクします。すると、プレイ履歴、プレイ時間、トロフィーがプロフィールに表示されます。

**PSNアカウントは必要ですか？**
いいえ。トロフィーは本体のユーザーから読み取ります。

**トロフィーをPSNに同期しますか？**
いいえ。本体のユーザーからトロフィーを読み取り、PSNではなくgowithme.clubに送信します。

**PS3HENで動作しますか？**
はい。4.86–4.93 HFWとPS3HEN 3.0.3–3.6.0で動作を確認しています。CFWでも同様に動作します。

**自動で起動しますか？**
はい。リンクするとプラグインが`/dev_hdd0/autoexec.bat`に追加され、起動時にwebMANが実行します。このファイルのほかの行はそのまま残ります。HENでは、HENを有効にした時点でプラグインが起動します。

**正しくセットアップされたか、動作中かを確認するには？**
「ネットワーク」にある**gowithme.club**をもう一度開いてください。プラグインが動作しているか、本体がリンクされているかが表示されます。

**1台のPS3を複数人で使っています。問題はありますか？**
いいえ。本体のユーザーごとに個別にリンクされ、それぞれの統計が記録されます。そのユーザーで**gowithme.club**を開き、表示されたコードを[gowithme.club/ps3](https://gowithme.club/ps3)で入力してください。

**オフラインでも使えますか？**
はい。記録はHDDで送信を待ち、本体がオンラインになると送信されます。

**インストール前のプレイ時間も記録できますか？**
いいえ。PS3はプレイ時間の履歴を保存しないため、プラグインの動作中にプレイしたゲームのみが記録されます。

**何が送信されますか？**
ゲームのタイトルIDと名前、各プレイの開始・終了時刻と長さ、獲得したトロフィーとその日時、本体のユーザー名、ファームウェアのバージョン、HENまたはCobraのバージョン、プラグインのバージョン、本体名、そしてPSIDのハッシュである匿名の本体識別子です。PSIDそのものは送信されず、IDPSは読み取りません。本体をリンクするまでは、コードの要求以外は何も送信しません。

**アンインストールするには？**
**gowithme.club**を開き、R1で「設定」を開いてから、**トラッカーを削除**を選びます。`autoexec.bat`からプラグインの行が削除され、ファイルのほかの部分はそのまま残ります。本体のリンクを解除するには、gowithme.clubの設定で本体の連携を解除してください。再起動後にXMBが起動しない場合は、[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)（英語）をご覧ください。

## ソースからビルド

プラグインとインストーラーは、どちらもSonyのCell SDK 4.75でビルドします。オープンなPSL1GHTツールチェーンではPRXをビルドできないためです。SDKはプロプライエタリなため同梱していません。

```bash
make test-host       # ホスト上のテスト、本体は不要
make vm              # sdk/cellのCell SDKを入れたx86_64 VM
make signing-tools   # ソースからビルドしたscetool
make sprx            # プラグイン
make pkg             # プラグインを含むインストーラー
```

## ほかのプラットフォーム

- **脱獄・CFW導入済みのゲーム機**：[PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **公式アカウント**：PlayStation · Steam · Xbox · Nintendo · Discord（[gowithme.club](https://gowithme.club)でリンク）

## サポート

[Telegramサポート](https://t.me/gowithme_club_support) · [GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) · プルリクエストも歓迎します。

## ライセンス

[MIT](../../LICENSE).

非公式のhomebrewであり、Sony Interactive Entertainmentとは提携しておらず、同社の承認も受けていません。PlayStationおよびPS3は、各権利者の商標です。
