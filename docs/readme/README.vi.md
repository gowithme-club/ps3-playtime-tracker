<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: toàn bộ lịch sử chơi game trong một hồ sơ, từ các máy PS5, PS3 và Switch đã mod và các tài khoản PlayStation, Steam, Xbox và Nintendo chính thức" width="100%"></a>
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
  <b>Tiếng Việt</b> ·
  <a href="README.id.md" lang="id">Bahasa Indonesia</a> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Bản phát hành mới nhất" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 chạy HEN hoặc CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Giấy phép MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Trình theo dõi thời gian chơi homebrew mã nguồn mở dành cho PS3 chạy PS3HEN
hoặc custom firmware. Ghi lại thời gian chơi, các phiên chơi, số giờ đã chơi và
danh hiệu, rồi đồng bộ lên hồ sơ [gowithme.club](https://gowithme.club) của
bạn. Không cần tài khoản PSN. Chỉ cần một gói cài đặt để thiết lập mọi thứ và
liên kết máy bằng mã QR.

**Yêu cầu:** PS3 chạy CFW, hoặc HFW với PS3HEN, đã cài webMAN, và một tài khoản gowithme.club miễn phí.<br>
**Đã thử trên:** 4.86–4.93 HFW kèm PS3HEN 3.0.3–3.6.0, CFW kèm Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Một hồ sơ gowithme.club hiển thị các game PS3: 128 giờ chơi và số giờ đã chơi ở từng game" width="100%">
</p>

## Tính năng

- Mọi phiên chơi, kèm thời điểm bắt đầu, kết thúc và thời lượng, cho game đĩa, game trên HDD và game PSN.
- Danh hiệu được đọc từ hồ sơ trên máy, không cần PSN.
- Trạng thái “đang chơi” trực tiếp trên hồ sơ của bạn; XMB cho biết bạn đã chơi bao lâu.
- Dữ liệu nằm chờ trên HDD, không mất khi mất mạng hay tắt máy; phiên chơi bị cắt ngang do tắt máy giữa chừng vẫn được giữ lại.
- Tự khởi động cùng máy và chạy nền.
- Thông báo và trình cài đặt có 19 ngôn ngữ, theo ngôn ngữ của máy.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Thống kê PS3 của cùng hồ sơ đó: số giờ, game, danh hiệu và danh hiệu bạch kim, lịch hoạt động, kỷ lục và số giờ theo tháng" width="100%">
</p>

## Cài đặt

1. Tải `gowithme.club_v<version>.pkg` từ
   [bản phát hành mới nhất](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   rồi cài bằng **Package Manager** trong cột Game, từ thư mục gốc của USB hoặc
   từ `/dev_hdd0/packages`.
2. Mở **gowithme.club** trong cột Network và chọn **Link this PS3**. Trình cài
   đặt sẽ cài plugin rồi hiện mã gồm sáu chữ số kèm mã QR.
3. Quét mã QR bằng điện thoại, hoặc nhập mã tại
   [gowithme.club/ps3](https://gowithme.club/ps3). Đăng nhập bằng Google,
   Telegram hoặc Discord; tài khoản mới được tạo ở lần đăng nhập đầu tiên.
   Plugin sẽ chạy ngay, không cần khởi động lại.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Trình cài đặt trên máy: “Link this console”, mã gồm sáu chữ số và mã QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Trình cài đặt sau khi liên kết: “Console linked” và mã QR của hồ sơ" width="49%">
</p>

Không cần FTP, không cần viết tệp cấu hình. Để cập nhật, hãy mở
**gowithme.club** và chọn **Update** khi ứng dụng báo có phiên bản mới; không cần
khởi động lại. Phiên bản trước 1.3.0 cần cập nhật thủ công: cài
`gowithme.club_v<version>.pkg` mới đè lên bản cũ rồi mở nó. Thiết lập và các
phiên chơi chưa gửi được giữ nguyên. Trợ giúp thêm:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (tiếng Anh).

## Câu hỏi thường gặp

**Làm sao theo dõi thời gian chơi trên PS3 chạy HEN hoặc CFW?**
Cài `gowithme.club_v<version>.pkg`, mở nó và liên kết máy bằng mã hiện ra. Sau đó các
phiên chơi, số giờ và danh hiệu sẽ xuất hiện trên hồ sơ của bạn.

**Có cần tài khoản PSN không?**
Không. Danh hiệu được đọc từ hồ sơ trên máy.

**Nó có đồng bộ danh hiệu lên PSN không?**
Không. Nó đọc danh hiệu từ hồ sơ trên máy và gửi lên gowithme.club, không phải
lên PSN.

**Có chạy được với PS3HEN không?**
Có. Đã thử trên 4.86–4.93 HFW với PS3HEN 3.0.3–3.6.0. Với CFW cũng hoạt động như vậy.

**Nó có tự khởi động không?**
Có. Khi liên kết, plugin được thêm vào `/dev_hdd0/autoexec.bat`, tệp mà webMAN
chạy lúc khởi động; các dòng khác trong tệp này được giữ nguyên. Trên HEN,
plugin khởi động ngay khi HEN được bật.

**Đã cài xong chưa? Nó có đang chạy không?**
Mở lại **gowithme.club** trong cột Network: ứng dụng sẽ cho biết plugin có đang
chạy không và máy đã được liên kết chưa.

**Nhiều người dùng chung một máy PS3. Có sao không?**
Không. Mỗi hồ sơ trên máy được liên kết riêng và có thống kê riêng: mở
**gowithme.club** trong hồ sơ cần liên kết và nhập mã của hồ sơ đó tại
[gowithme.club/ps3](https://gowithme.club/ps3).

**Có hoạt động khi không có mạng không?**
Có. Dữ liệu nằm chờ trên HDD và được gửi đi khi máy có mạng.

**Có tính được thời gian chơi từ trước khi cài không?**
Không. PS3 không lưu lịch sử thời gian chơi, nên chỉ những game chơi khi plugin
đang chạy mới được tính.

**Nó gửi những gì?**
Title ID và tên game, thời điểm bắt đầu, kết thúc và thời lượng của từng phiên
chơi, danh hiệu đã mở khóa kèm thời điểm, tên hồ sơ trên máy, phiên bản
firmware, HEN hoặc Cobra, phiên bản plugin, tên máy và một mã định danh máy ẩn
danh, là mã băm từ PSID. Bản thân PSID không bao giờ được gửi đi, và IDPS không
được đọc. Khi máy chưa được liên kết, không có gì được gửi đi ngoài yêu cầu lấy
mã.

**Gỡ bỏ thế nào?**
Mở **gowithme.club**, nhấn R1 để vào Settings, rồi chọn **Remove the tracker**. Dòng
của plugin bị xóa khỏi `autoexec.bat`; phần còn lại của tệp được giữ nguyên.
Để hủy liên kết máy, hãy ngắt kết nối máy trong phần cài đặt gowithme.club của
bạn. Nếu XMB không khởi động sau khi khởi động lại máy, hãy xem
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (tiếng Anh).

## Biên dịch từ mã nguồn

Cả plugin lẫn trình cài đặt đều được build bằng Cell SDK 4.75 của Sony: bộ
công cụ mã nguồn mở PSL1GHT không build được PRX. SDK này là phần mềm độc quyền
và không được kèm theo.

```bash
make test-host       # kiểm thử trên máy tính, không cần máy chơi game
make vm              # máy ảo x86_64 với Cell SDK từ sdk/cell
make signing-tools   # scetool, build từ mã nguồn
make sprx            # plugin
make pkg             # trình cài đặt có sẵn plugin bên trong
```

## Nền tảng khác

- **Máy đã mod:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Tài khoản chính thức:** PlayStation · Steam · Xbox · Nintendo · Discord, trên [gowithme.club](https://gowithme.club)

## Hỗ trợ

[Hỗ trợ qua Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
luôn hoan nghênh pull request.

## Giấy phép

[MIT](../../LICENSE).

Homebrew không chính thức, không trực thuộc và không được Sony Interactive
Entertainment chứng thực. PlayStation và PS3 là nhãn hiệu của các chủ sở hữu
tương ứng.
