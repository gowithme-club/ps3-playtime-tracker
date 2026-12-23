<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: koko pelihistoriasi yhdessä profiilissa, modatuilta PS5-, PS3- ja Switch-konsoleilta sekä virallisilta PlayStation-, Steam-, Xbox- ja Nintendo-tileiltä" width="100%"></a>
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
  <b>Suomi</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Uusin julkaisu" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3, jossa on HEN tai CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="MIT-lisenssi" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Avoimen lähdekoodin homebrew-sovellus peliajan seurantaan PS3:lla, jossa on
PS3HEN tai custom firmware (CFW). Se kirjaa peliajan, pelikerrat, pelatut
tunnit ja trophyt ja siirtää ne profiiliisi palvelussa
[gowithme.club](https://gowithme.club). PSN-tiliä ei tarvita. Yksi
asennuspaketti asentaa kaiken ja yhdistää konsolin QR-koodilla.

**Vaatimukset:** PS3, jossa on CFW tai HFW ja PS3HEN sekä asennettu webMAN, ja ilmainen tili palvelussa gowithme.club.<br>
**Testattu:** 4.86–4.93 HFW ja PS3HEN 3.0.3–3.6.0, CFW ja Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Profiili palvelussa gowithme.club ja sen PS3-pelit: 128 tuntia peliaikaa ja kussakin pelissä pelatut tunnit" width="100%">
</p>

## Ominaisuudet

- Jokainen pelikerta alkamis- ja päättymisaikoineen ja kestoineen levy-, kiintolevy- ja PSN-peleissä.
- Trophyt luetaan konsolin profiilista ilman PSN:ää.
- Reaaliaikainen ”pelaa nyt” -tila profiilissasi; XMB näyttää, kuinka kauan pelasit.
- Tiedot odottavat jonossa kiintolevyllä ja säilyvät, vaikka verkkoyhteys tai virta katkeaisi; myös pelikerta, joka katkeaa konsolin sammuttamiseen kesken pelin, säilyy.
- Käynnistyy konsolin mukana ja toimii taustalla.
- Ilmoitukset ja asennusohjelma 19 kielellä konsolin kielen mukaan.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Saman profiilin PS3-tilastot: tunnit, pelit, trophyt ja platinat, aktiivisuuskalenteri, ennätykset ja tunnit kuukausittain" width="100%">
</p>

## Asennus

1. Lataa `gowithme.club_v<version>.pkg`
   [uusimmasta julkaisusta](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   ja asenna se Peli-sarakkeen kohdasta **Package Manager** USB-muistitikun
   juuresta tai kansiosta `/dev_hdd0/packages`.
2. Avaa Verkko-sarakkeesta **gowithme.club** ja valitse **Yhdistä PS3**.
   Asennusohjelma asentaa lisäosan ja näyttää kuusinumeroisen koodin ja
   QR-koodin.
3. Skannaa QR-koodi puhelimellasi tai syötä koodi osoitteessa
   [gowithme.club/ps3](https://gowithme.club/ps3). Kirjaudu sisään Google-,
   Telegram- tai Discord-tilillä; uusi tili luodaan ensimmäisellä
   kirjautumiskerralla. Lisäosa käynnistyy heti ilman uudelleenkäynnistystä.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="Asennusohjelma konsolilla: Link this console, kuusinumeroinen koodi ja QR-koodi" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="Asennusohjelma yhdistämisen jälkeen: Console linked ja profiilin QR-koodi" width="49%">
</p>

FTP:tä ei tarvita, eikä asetustiedostoa tarvitse kirjoittaa. Päivitä avaamalla
**gowithme.club** ja valitsemalla **Päivitä**, kun se tarjoaa uutta versiota;
uudelleenkäynnistystä ei tarvita. Versiota 1.3.0 vanhempi versio päivitetään
käsin: asenna uusi `gowithme.club_v<version>.pkg` vanhan päälle ja avaa se.
Asetukset ja lähettämättömät pelikerrat säilyvät. Lisäohjeita:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (englanniksi).

## Usein kysyttyä

**Miten seuraan peliaikaa PS3:lla, jossa on HEN tai CFW?**
Asenna `gowithme.club_v<version>.pkg`, avaa se ja yhdistä konsoli sen näyttämällä
koodilla. Pelikerrat, tunnit ja trophyt näkyvät sen jälkeen profiilissasi.

**Tarvitsenko PSN-tilin?**
Et. Trophyt luetaan konsolin profiilista.

**Synkronoiko se trophyt PSN:ään?**
Ei. Se lukee trophyt konsolin profiilista ja lähettää ne palveluun
gowithme.club, ei PSN:ään.

**Toimiiko se PS3HEN:n kanssa?**
Toimii. Se on testattu versioilla 4.86–4.93 HFW ja PS3HEN 3.0.3–3.6.0. CFW:llä se toimii
samalla tavalla.

**Käynnistyykö se itsestään?**
Käynnistyy. Yhdistäminen lisää lisäosan tiedostoon `/dev_hdd0/autoexec.bat`,
jonka webMAN suorittaa käynnistyksen yhteydessä; tiedoston muut rivit säilyvät
ennallaan. HEN-konsolilla lisäosa käynnistyy, kun HEN on otettu käyttöön.

**Onko se asennettu? Onko se käynnissä?**
Avaa **gowithme.club** uudelleen Verkko-sarakkeesta: se kertoo, onko lisäosa
käynnissä ja onko konsoli yhdistetty.

**Samaa PS3-konsolia käyttää useampi ihminen. Haittaako se?**
Ei. Jokainen konsoliprofiili yhdistetään erikseen ja saa omat tilastonsa: avaa
**gowithme.club** kyseisellä profiililla ja syötä sen koodi osoitteessa
[gowithme.club/ps3](https://gowithme.club/ps3).

**Toimiiko se ilman verkkoyhteyttä?**
Toimii. Tiedot odottavat kiintolevyllä ja lähtevät, kun konsoli on taas
verkossa.

**Voiko se laskea peliaikaa ajalta ennen asennusta?**
Ei. PS3 ei säilytä peliaikahistoriaa, joten vain ne pelit lasketaan, joita
pelattiin lisäosan ollessa käynnissä.

**Mitä se lähettää?**
Pelin title ID:n ja nimen, kunkin pelikerran alkamis- ja päättymisajan ja
keston, avatut trophyt ja niiden ajat, konsoliprofiilin nimen,
järjestelmäohjelmiston version, HEN- tai Cobra-version, lisäosan version,
konsolin nimen sekä anonyymin konsolitunnisteen, joka on PSID:n tiiviste. Itse
PSID:tä ei koskaan lähetetä, eikä IDPS:ää lueta. Ennen kuin konsoli on
yhdistetty, se lähettää vain koodipyynnön.

**Miten poistan sen?**
Avaa **gowithme.club**, avaa Asetukset painamalla R1 ja valitse sitten
**Poista seuranta**. Lisäosan rivi poistuu tiedostosta `autoexec.bat`; tiedoston
muu sisältö säilyy. Konsolin yhdistämisen voit poistaa asetuksistasi palvelussa
gowithme.club. Jos XMB ei käynnisty uudelleenkäynnistyksen jälkeen, katso
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (englanniksi).

## Kääntäminen lähdekoodista

Sekä lisäosa että asennusohjelma käännetään Sonyn Cell SDK:n versiolla 4.75:
avoimella PSL1GHT-työkaluketjulla ei voi kääntää PRX-tiedostoa. SDK on suljettu
ohjelmisto, eikä se sisälly repositorioon.

```bash
make test-host       # testit tietokoneella, konsolia ei tarvita
make vm              # x86_64-virtuaalikone, jossa on Cell SDK kansiosta sdk/cell
make signing-tools   # scetool, käännetään lähdekoodista
make sprx            # lisäosa
make pkg             # asennusohjelma, jonka sisällä on lisäosa
```

## Muut alustat

- **Modatut konsolit:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Viralliset tilit:** PlayStation · Steam · Xbox · Nintendo · Discord palvelussa [gowithme.club](https://gowithme.club)

## Tuki

[Tuki Telegramissa](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requestit ovat tervetulleita.

## Lisenssi

[MIT](../../LICENSE).

Epävirallinen homebrew, jolla ei ole yhteyttä Sony Interactive Entertainmentiin
ja jota se ei ole hyväksynyt. PlayStation ja PS3 ovat omistajiensa
tavaramerkkejä.
