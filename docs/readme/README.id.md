<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: seluruh riwayat game Anda dalam satu profil, dari konsol PS5, PS3, dan Switch yang dimodifikasi serta akun resmi PlayStation, Steam, Xbox, dan Nintendo" width="100%"></a>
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
  <b>Bahasa Indonesia</b> ·
  <a href="README.uk.md" lang="uk">Українська</a> ·
  <a href="README.ar.md" lang="ar">العربية</a>
</p>

<p align="center">
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Rilis terbaru" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 dengan HEN atau CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Lisensi MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Pelacak waktu bermain homebrew open source untuk PS3 dengan PS3HEN atau custom
firmware. Pelacak ini mencatat waktu bermain, sesi bermain, jam bermain, dan
trofi, lalu menyinkronkannya ke profil Anda di
[gowithme.club](https://gowithme.club). Tidak perlu akun PSN. Satu paket
installer memasang semuanya dan menautkan konsol lewat kode QR.

**Persyaratan:** PS3 dengan CFW, atau HFW dengan PS3HEN, yang sudah terpasang webMAN, serta akun gowithme.club gratis.<br>
**Diuji pada:** 4.86–4.93 HFW dengan PS3HEN 3.0.3–3.6.0, CFW dengan Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Profil gowithme.club yang menampilkan game PS3: 128 jam waktu bermain dan jam bermain di setiap game" width="100%">
</p>

## Fitur

- Setiap sesi bermain dengan waktu mulai, waktu selesai, dan durasinya, untuk game disc, HDD, dan PSN.
- Trofi dibaca dari profil di konsol, tanpa PSN.
- Status “sedang bermain” secara real-time di profil Anda; XMB menampilkan berapa lama Anda bermain.
- Laporan disimpan dalam antrean di HDD dan tetap aman saat offline atau saat konsol dimatikan; sesi yang terpotong karena konsol dimatikan di tengah permainan tetap tersimpan.
- Berjalan otomatis saat konsol dinyalakan dan bekerja di latar belakang.
- Notifikasi dan installer dalam 19 bahasa, mengikuti bahasa konsol.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Statistik PS3 dari profil yang sama: jam, game, trofi dan platinum, kalender aktivitas, rekor, serta jam per bulan" width="100%">
</p>

## Instalasi

1. Unduh `gowithme.club_v<version>.pkg` dari
   [rilis terbaru](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   lalu instal dengan **Package Manager** di kolom Game, dari root flashdisk USB
   atau dari `/dev_hdd0/packages`.
2. Buka **gowithme.club** di kolom Network, lalu pilih **Link this PS3**.
   Installer memasang plugin dan menampilkan kode enam digit beserta kode QR.
3. Pindai kode QR dengan ponsel atau masukkan kode di
   [gowithme.club/ps3](https://gowithme.club/ps3). Masuk dengan Google,
   Telegram, atau Discord; akun baru dibuat saat pertama kali masuk. Plugin
   langsung berjalan tanpa restart.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Installer di konsol: “Link this console”, kode enam digit, dan kode QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Installer setelah konsol tertaut: “Console linked” dan kode QR profil" width="49%">
</p>

Tidak perlu FTP dan tidak perlu menulis file konfigurasi. Untuk memperbarui,
buka **gowithme.club** dan pilih **Update** saat versi baru ditawarkan; tidak
perlu restart. Versi sebelum 1.3.0 diperbarui secara manual: instal
`gowithme.club_v<version>.pkg` yang baru di atas yang lama, lalu buka. Pengaturan
dan sesi yang belum terkirim tetap tersimpan. Bantuan lainnya:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (dalam bahasa Inggris).

## Pertanyaan umum

**Bagaimana cara melacak waktu bermain di PS3 dengan HEN atau CFW?**
Instal `gowithme.club_v<version>.pkg`, buka, lalu tautkan konsol dengan kode yang
ditampilkan. Setelah itu, sesi, jam bermain, dan trofi akan muncul di profil
Anda.

**Apakah perlu akun PSN?**
Tidak. Trofi dibaca dari profil di konsol.

**Apakah trofi disinkronkan ke PSN?**
Tidak. Trofi dibaca dari profil di konsol dan dikirim ke gowithme.club, bukan ke
PSN.

**Apakah bisa dipakai dengan PS3HEN?**
Bisa. Pelacak ini diuji pada 4.86–4.93 HFW dengan PS3HEN 3.0.3–3.6.0. Di CFW, cara
kerjanya sama.

**Apakah pelacak berjalan otomatis?**
Ya. Saat konsol ditautkan, plugin ditambahkan ke `/dev_hdd0/autoexec.bat`, yang
dijalankan webMAN saat boot; baris lain di file tersebut tidak diubah. Di HEN,
plugin berjalan setelah HEN diaktifkan.

**Apakah sudah terpasang? Apakah sedang berjalan?**
Buka lagi **gowithme.club** di kolom Network: di sana terlihat apakah plugin
berjalan dan apakah konsol sudah tertaut.

**Beberapa orang memakai satu PS3. Apakah itu masalah?**
Tidak. Setiap profil konsol ditautkan secara terpisah dan mendapatkan
statistiknya sendiri: buka **gowithme.club** di profil tersebut dan masukkan
kodenya di [gowithme.club/ps3](https://gowithme.club/ps3).

**Apakah bisa bekerja offline?**
Bisa. Laporan menunggu di HDD dan dikirim saat konsol online.

**Apakah waktu bermain sebelum instalasi bisa dihitung?**
Tidak. PS3 tidak menyimpan riwayat waktu bermain, jadi hanya game yang dimainkan
saat plugin berjalan yang dihitung.

**Data apa saja yang dikirim?**
Title ID dan nama game, kapan setiap sesi dimulai dan berakhir serta berapa
lama sesi berlangsung, trofi yang diraih beserta waktunya, nama profil konsol,
versi firmware, HEN, atau Cobra, versi plugin, nama konsol, dan pengenal konsol
anonim berupa hash dari PSID-nya. PSID itu sendiri tidak pernah dikirim, dan
IDPS tidak dibaca. Sebelum konsol ditautkan, tidak ada yang dikirim selain
permintaan kode.

**Bagaimana cara menghapusnya?**
Buka **gowithme.club**, tekan R1 untuk Settings, lalu pilih **Remove the tracker**. Baris
plugin dihapus dari `autoexec.bat`; bagian lain file tetap utuh. Untuk
menghapus tautan konsol, putuskan koneksinya di pengaturan akun Anda di
gowithme.club. Jika XMB tidak muncul setelah restart, lihat
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (dalam bahasa Inggris).

## Build dari kode sumber

Plugin dan installer sama-sama di-build dengan Cell SDK 4.75 dari Sony:
toolchain open source PSL1GHT tidak bisa membuat PRX. SDK ini berlisensi
tertutup dan tidak disertakan.

```bash
make test-host       # tes di komputer, tanpa konsol
make vm              # VM x86_64 dengan Cell SDK dari sdk/cell
make signing-tools   # scetool, di-build dari kode sumber
make sprx            # plugin
make pkg             # installer dengan plugin di dalamnya
```

## Platform lain

- **Konsol yang dimodifikasi:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Akun resmi:** PlayStation · Steam · Xbox · Nintendo · Discord, di [gowithme.club](https://gowithme.club)

## Dukungan

[Dukungan di Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull request dipersilakan.

## Lisensi

[MIT](../../LICENSE).

Homebrew tidak resmi, tidak berafiliasi dengan maupun didukung oleh Sony
Interactive Entertainment. PlayStation dan PS3 adalah merek dagang dari
pemiliknya masing-masing.
