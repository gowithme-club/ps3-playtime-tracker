<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: tüm oyun geçmişiniz tek profilde, modlu PS5, PS3 ve Switch konsollarından ve resmî PlayStation, Steam, Xbox ve Nintendo hesaplarından" width="100%"></a>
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
  <b>Türkçe</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Son sürüm" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="HEN veya CFW yüklü PS3" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT lisansı" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

PS3HEN veya CFW yüklü PS3 için açık kaynaklı homebrew oynama süresi takip
aracı. Oynama süresini, oyun oturumlarını, oynanan saatleri ve kupaları kaydeder
ve [gowithme.club](https://gowithme.club) profilinize aktarır. PSN hesabı
gerekmez. Tek bir yükleyici paket her şeyi kurar ve konsolu QR koduyla
ilişkilendirir.

**Gerekenler:** webMAN kurulu, CFW ya da PS3HEN'li HFW çalıştıran bir PS3 ve ücretsiz bir gowithme.club hesabı.<br>
**Test edilen sürüm:** 4.86–4.93 HFW, PS3HEN 3.0.3–3.6.0 ile; CFW, Cobra 8.2–8.5 ile.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="PS3 oyunlarını gösteren bir gowithme.club profili: 128 saat oynama süresi ve her oyunda oynanan saatler" width="100%">
</p>

## Özellikler

- Disk, HDD ve PSN oyunlarında her oyun oturumunun başlangıcı, bitişi ve süresi.
- Kupalar PSN olmadan, konsoldaki profilden okunur.
- Profilinizde canlı “şu an oynuyor” durumu; XMB ne kadar oynadığınızı gösterir.
- Raporlar HDD'de sırada bekler, çevrimdışı kalmaktan ya da konsolun kapanmasından etkilenmez; oyunun ortasında konsol kapatılınca yarıda kalan oturum da korunur.
- Konsolla birlikte başlar ve arka planda çalışır.
- Bildirimler ve yükleyici 19 dilde, konsolun diline göre.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Aynı profilin PS3 istatistikleri: saatler, oyunlar, kupalar ve platinler, etkinlik takvimi, rekorlar ve aylara göre saatler" width="100%">
</p>

## Kurulum

1. [Son sürüm](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   sayfasından `gowithme.club_v<version>.pkg` dosyasını indirin ve Oyun (Game)
   sütunundaki **Package Manager** ile USB belleğin kök dizininden ya da
   `/dev_hdd0/packages` klasöründen kurun.
2. Ağ sütununda **gowithme.club** öğesini açın ve **Bu PS3'ü ilişkilendir**
   seçeneğini seçin. Yükleyici eklentiyi kurar ve QR koduyla birlikte altı
   haneli bir kod gösterir.
3. QR kodunu telefonunuzla tarayın ya da kodu
   [gowithme.club/ps3](https://gowithme.club/ps3) adresinde girin. Google,
   Telegram veya Discord ile giriş yapın; ilk girişte yeni bir hesap oluşturulur.
   Eklenti, yeniden başlatmaya gerek kalmadan hemen çalışmaya başlar.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Konsoldaki yükleyici: “Link this console”, altı haneli kod ve QR kodu" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="İlişkilendirmeden sonra yükleyici: “Console linked” ve profilin QR kodu" width="49%">
</p>

FTP gerekmez, yapılandırma dosyası yazmanız da gerekmez. Güncellemek için
**gowithme.club** öğesini açın ve yeni bir sürüm önerdiğinde **Güncelle**
seçeneğini seçin; konsolu yeniden başlatmanız gerekmez. 1.3.0'dan önceki
sürümler elle güncellenir: yeni `gowithme.club_v<version>.pkg` dosyasını
eskisinin üzerine kurup açın. Ayarlar ve gönderilmemiş oturumlar korunur. Daha
fazla yardım:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (İngilizce).

## Sık sorulan sorular

**HEN veya CFW yüklü PS3'te oynama süresi nasıl takip edilir?**
`gowithme.club_v<version>.pkg` paketini kurun, açın ve gösterdiği kodla konsolu
ilişkilendirin. Ardından oturumlar, saatler ve kupalar profilinizde görünür.

**PSN hesabı gerekir mi?**
Hayır. Kupalar konsoldaki profilden okunur.

**Kupaları PSN ile senkronize eder mi?**
Hayır. Kupaları konsoldaki profilden okur ve PSN'e değil, gowithme.club
sunucusuna gönderir.

**PS3HEN ile çalışır mı?**
Evet. 4.86–4.93 HFW üzerinde PS3HEN 3.0.3–3.6.0 ile test edildi. CFW'de de aynı şekilde
çalışır.

**Kendiliğinden başlar mı?**
Evet. İlişkilendirme, eklentiyi `/dev_hdd0/autoexec.bat` dosyasına ekler;
webMAN bu dosyayı açılışta çalıştırır. Dosyadaki diğer satırlar olduğu gibi
kalır. HEN'de eklenti, HEN etkinleştirildiğinde başlar.

**Kuruldu mu? Çalışıyor mu?**
Ağ (Network) sütununda **gowithme.club** öğesini yeniden açın: eklentinin
çalışıp çalışmadığını ve konsolun ilişkilendirilip ilişkilendirilmediğini
gösterir.

**Bir PS3'ü birkaç kişi kullanıyor. Sorun olur mu?**
Hayır. Her konsol profili ayrı ayrı ilişkilendirilir ve kendi istatistiklerini
alır: o profilde **gowithme.club** öğesini açın ve kodunu
[gowithme.club/ps3](https://gowithme.club/ps3) adresinde girin.

**Çevrimdışı çalışır mı?**
Evet. Raporlar HDD'de bekler ve konsol çevrimiçi olunca gönderilir.

**Kurulumdan önceki oynama süresini sayabilir mi?**
Hayır. PS3 oynama süresi geçmişi tutmaz; bu yüzden yalnızca eklenti çalışırken
oynanan oyunlar sayılır.

**Neler gönderiliyor?**
Oyunun title ID'si ve adı, her oturumun başlangıç ve bitiş zamanı ile süresi,
kazanılan kupalar ve kazanılma zamanları, konsol profil adı, sistem yazılımı,
HEN veya Cobra sürümü, eklenti sürümü, konsolun adı ve anonim bir konsol
tanımlayıcısı (PSID'nin hash'i). PSID'nin kendisi asla gönderilmez, IDPS ise
okunmaz. Konsol ilişkilendirilene kadar kod isteği dışında hiçbir şey
gönderilmez.

**Nasıl kaldırılır?**
Önce **gowithme.club** öğesini açın, sonra Ayarlar için R1 tuşuna basın,
ardından **Takibi kaldır** seçeneğini seçin. Eklentinin satırı `autoexec.bat`
dosyasından silinir; dosyanın geri kalanı olduğu gibi kalır. Konsolun ilişkisini
kesmek için gowithme.club ayarlarınızda bağlantısını kesin. Yeniden başlatmadan
sonra XMB açılmazsa [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (İngilizce)
belgesine bakın.

## Kaynaktan derleme

Hem eklenti hem de yükleyici Sony'nin Cell SDK 4.75 sürümüyle derlenir: açık
kaynaklı PSL1GHT araç zinciri PRX derleyemez. SDK kapalı kaynaklıdır ve depoya
dahil değildir.

```bash
make test-host       # bilgisayarda çalışan testler, konsol gerekmez
make vm              # sdk/cell içindeki Cell SDK ile x86_64 sanal makine
make signing-tools   # scetool, kaynaktan derlenir
make sprx            # eklenti
make pkg             # içinde eklentiyle birlikte yükleyici
```

## Diğer platformlar

- **Modlu konsollar:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Resmî hesaplar:** PlayStation · Steam · Xbox · Nintendo · Discord, [gowithme.club](https://gowithme.club) sitesinde

## Destek

[Telegram'da destek](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull request'lere açığız.

## Lisans

[MIT](../../LICENSE).

Resmî olmayan homebrew; Sony Interactive Entertainment ile bağlantılı değildir
ve onun tarafından onaylanmamıştır. PlayStation ve PS3, ilgili sahiplerinin
ticari markalarıdır.
