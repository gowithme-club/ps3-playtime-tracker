<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: tutta la tua storia di gioco in un unico profilo, da console PS5, PS3 e Switch modificate e dagli account ufficiali PlayStation, Steam, Xbox e Nintendo" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <a href="README.es.md" lang="es">Español</a> ·
  <a href="README.de.md" lang="de">Deutsch</a> ·
  <b>Italiano</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Ultima versione" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 con HEN o CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licenza MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Un tracker del tempo di gioco homebrew e open source per PS3 con PS3HEN o
custom firmware. Registra tempo di gioco, sessioni di gioco, ore giocate e
trofei e li sincronizza con il tuo profilo su [gowithme.club](https://gowithme.club).
Non serve un account PSN. Un unico pacchetto di installazione configura tutto e
collega la console tramite un codice QR.

**Requisiti:** una PS3 con CFW, o con HFW e PS3HEN, con webMAN installato, e un account gowithme.club gratuito.<br>
**Testato su:** 4.86–4.93 HFW con PS3HEN 3.0.3–3.6.0, CFW con Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Un profilo gowithme.club con i suoi giochi PS3: 128 ore di gioco e le ore giocate in ciascun gioco" width="100%">
</p>

## Funzionalità

- Ogni sessione di gioco con inizio, fine e durata, per i giochi su disco, su HDD e PSN.
- Trofei letti dal profilo sulla console, senza PSN.
- Stato «sta giocando» in tempo reale sul tuo profilo; l’XMB mostra per quanto hai giocato.
- I dati restano in coda sull’HDD anche se la console è offline o spenta; una sessione interrotta spegnendo la console a metà partita viene conservata.
- Si avvia con la console e funziona in background.
- Notifiche e installer in 19 lingue, nella lingua della console.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Le statistiche PS3 dello stesso profilo: ore, giochi, trofei e platini, un calendario delle attività, record e ore per mese" width="100%">
</p>

## Installazione

1. Scarica `gowithme.club_v<version>.pkg` dall’[ultima
   versione](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   e installalo con **Package Manager** nella colonna Gioco (Game), dalla
   radice di una chiavetta USB o da `/dev_hdd0/packages`.
2. Apri **gowithme.club** nella colonna Rete e scegli **Collega questa PS3**.
   L’installer installa il plugin e mostra un codice a sei cifre con un codice
   QR.
3. Scansiona il codice QR con il telefono, oppure inserisci il codice su
   [gowithme.club/ps3](https://gowithme.club/ps3). Accedi con Google,
   Telegram o Discord; al primo accesso viene creato un nuovo account. Il plugin
   si avvia subito, senza riavviare la console.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="L’installer sulla console: «Link this console», un codice a sei cifre e un codice QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="L’installer dopo il collegamento: «Console linked» e il codice QR del profilo" width="49%">
</p>

Niente FTP e nessun file di configurazione da scrivere. Per aggiornare, apri
**gowithme.club** e scegli **Aggiorna** quando propone una nuova versione; non
serve riavviare la console. Una versione precedente alla 1.3.0 si aggiorna
manualmente: installa il nuovo `gowithme.club_v<version>.pkg` sopra il vecchio e
aprilo. Le impostazioni e le sessioni non ancora inviate vengono conservate.
Risoluzione dei problemi:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (in inglese).

## Domande frequenti

**Come si tiene traccia del tempo di gioco su una PS3 con HEN o CFW?**
Installa `gowithme.club_v<version>.pkg`, aprilo e collega la console con il codice che
mostra. Sessioni, ore e trofei compariranno poi sul tuo profilo.

**Serve un account PSN?**
No. I trofei vengono letti dal profilo sulla console.

**Sincronizza i trofei con il PSN?**
No. Legge i trofei dal profilo sulla console e li invia a gowithme.club, non al
PSN.

**Funziona con PS3HEN?**
Sì. È stato testato su 4.86–4.93 HFW con PS3HEN 3.0.3–3.6.0. Con CFW funziona allo stesso
modo.

**Si avvia da solo?**
Sì. Il collegamento aggiunge il plugin a `/dev_hdd0/autoexec.bat`, che webMAN
esegue all’avvio; le altre righe del file restano invariate. Con HEN il plugin
si avvia non appena HEN è attivo.

**È stato installato? È in esecuzione?**
Apri di nuovo **gowithme.club** nella colonna Rete: indica se il plugin è in
esecuzione e se la console è collegata.

**Più persone usano la stessa PS3. È un problema?**
No. Ogni profilo della console si collega separatamente e ha le sue statistiche:
apri **gowithme.club** da quel profilo e inserisci il suo codice su
[gowithme.club/ps3](https://gowithme.club/ps3).

**Funziona offline?**
Sì. I dati restano in attesa sull’HDD e vengono inviati appena la console è
online.

**Può contare il tempo di gioco precedente all’installazione?**
No. La PS3 non conserva una cronologia del tempo di gioco, quindi vengono
contati solo i giochi avviati con il plugin in esecuzione.

**Cosa invia?**
Il title ID e il nome del gioco, quando è iniziata e finita ogni sessione e
quanto è durata, i trofei sbloccati con i relativi orari, il nome del profilo
della console, la versione del firmware, di HEN o di Cobra, la versione del
plugin, il nome della console e un identificativo anonimo della console, cioè
un hash del suo PSID. Il PSID in sé non viene mai inviato e l’IDPS non viene
letto. Finché la console non è collegata, non viene inviato nulla tranne la
richiesta di un codice.

**Come lo rimuovo?**
Apri **gowithme.club**, premi R1 per Impostazioni, poi scegli
**Rimuovi il tracker**. La sua riga viene tolta da `autoexec.bat`; il resto del
file rimane invariato. Puoi scollegare la console nelle impostazioni del tuo
profilo su gowithme.club. Se dopo un riavvio l’XMB non parte, consulta
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (in inglese).

## Compilazione dal codice sorgente

Sia il plugin sia l’installer si compilano con il Cell SDK 4.75 di Sony: la
toolchain open source PSL1GHT non è in grado di compilare un PRX. L’SDK è
proprietario e non è incluso.

```bash
make test-host       # test sul computer, senza console
make vm              # VM x86_64 con il Cell SDK da sdk/cell
make signing-tools   # scetool, compilato dal sorgente
make sprx            # il plugin
make pkg             # l’installer con il plugin al suo interno
```

## Altre piattaforme

- **Console modificate:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Account ufficiali:** PlayStation · Steam · Xbox · Nintendo · Discord, su [gowithme.club](https://gowithme.club)

## Supporto

[Supporto su Telegram](https://t.me/gowithme_club_support) ·
[Issue su GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
le pull request sono benvenute.

## Licenza

[MIT](../../LICENSE).

Homebrew non ufficiale, non affiliato a Sony Interactive Entertainment né
approvato da essa. PlayStation e PS3 sono marchi dei rispettivi proprietari.
