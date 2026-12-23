<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club : tout votre historique de jeu dans un seul profil, depuis des consoles PS5, PS3 et Switch modifiées et des comptes officiels PlayStation, Steam, Xbox et Nintendo" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <b>Français</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Dernière version" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 sous HEN ou CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licence MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Un outil homebrew open source de suivi du temps de jeu pour PS3 sous PS3HEN ou
sous firmware personnalisé (CFW). Il enregistre le temps de jeu, les sessions de
jeu, les heures jouées et les trophées, et les synchronise avec votre profil sur
[gowithme.club](https://gowithme.club). Aucun compte PSN requis. Un seul paquet
d’installation met tout en place et associe la console par code QR.

**Prérequis :** une PS3 en CFW, ou en HFW avec PS3HEN, avec webMAN installé, et un compte gowithme.club gratuit.<br>
**Testé sur :** 4.86–4.93 HFW avec PS3HEN 3.0.3–3.6.0, CFW avec Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Un profil gowithme.club avec ses jeux PS3 : 128 heures de jeu et les heures jouées dans chaque jeu" width="100%">
</p>

## Fonctionnalités

- Chaque session de jeu avec son début, sa fin et sa durée, pour les jeux sur disque, sur disque dur et PSN.
- Les trophées, lus dans le profil de la console, sans PSN.
- Statut « en jeu » en direct sur votre profil ; le XMB affiche combien de temps vous avez joué.
- Les envois attendent sur le disque dur, même hors ligne ou console éteinte ; une session interrompue parce que la console a été éteinte en pleine partie est conservée.
- Démarre avec la console et tourne en arrière-plan.
- Notifications et installateur en 19 langues, dans la langue de la console.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Les statistiques PS3 du même profil : heures, jeux, trophées et platines, calendrier d’activité, records et heures par mois" width="100%">
</p>

## Installation

1. Téléchargez `gowithme.club_v<version>.pkg` depuis la
   [dernière version](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   et installez-le avec **Package Manager** dans la colonne Jeu, depuis la
   racine d’une clé USB ou depuis `/dev_hdd0/packages`.
2. Ouvrez **gowithme.club** dans la colonne Réseau et choisissez
   **Associer cette PS3**. L’installateur met en place le plugin et affiche un
   code à six chiffres avec un code QR.
3. Scannez le code QR avec votre téléphone, ou saisissez le code sur
   [gowithme.club/ps3](https://gowithme.club/ps3). Connectez-vous avec Google,
   Telegram ou Discord ; un compte est créé à la première connexion. Le plugin
   se lance aussitôt, sans redémarrage.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="L’installateur sur la console : « Link this console », un code à six chiffres et un code QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="L’installateur après l’association : « Console linked » et un code QR du profil" width="49%">
</p>

Pas de FTP ni de fichier de configuration à écrire. Pour mettre à jour, ouvrez
**gowithme.club** et choisissez **Mettre à jour** quand il propose une nouvelle
version ; aucun redémarrage n’est nécessaire. Une version antérieure à la 1.3.0
se met à jour manuellement : installez le nouveau `gowithme.club_v<version>.pkg`
par-dessus l’ancien et ouvrez-le. Les paramètres et les sessions non envoyées
sont conservés.
Plus d’aide : [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (en anglais).

## Questions fréquentes

**Comment suivre mon temps de jeu sur une PS3 sous HEN ou CFW ?**
Installez `gowithme.club_v<version>.pkg`, ouvrez-le et associez la console avec le code
affiché. Les sessions, les heures et les trophées apparaissent ensuite sur votre
profil.

**Faut-il un compte PSN ?**
Non. Les trophées sont lus dans le profil de la console.

**Synchronise-t-il les trophées avec le PSN ?**
Non. Il lit les trophées dans le profil de la console et les envoie à
gowithme.club, pas au PSN.

**Fonctionne-t-il avec PS3HEN ?**
Oui. Il a été testé sur HFW 4.86–4.93 avec PS3HEN 3.0.3–3.6.0. En CFW, il fonctionne de la
même façon.

**Démarre-t-il tout seul ?**
Oui. L’association ajoute le plugin à `/dev_hdd0/autoexec.bat`, que webMAN
exécute au démarrage ; les autres lignes de ce fichier restent inchangées. Sous
HEN, le plugin démarre dès que HEN est activé.

**L’installation a-t-elle réussi ? Le plugin tourne-t-il ?**
Rouvrez **gowithme.club** dans la colonne Réseau : il indique si le plugin tourne
et si la console est associée.

**Plusieurs personnes partagent une PS3. Est-ce un problème ?**
Non. Chaque profil de la console est associé séparément et a ses propres
statistiques : ouvrez **gowithme.club** depuis ce profil et saisissez son code
sur [gowithme.club/ps3](https://gowithme.club/ps3).

**Fonctionne-t-il hors ligne ?**
Oui. Les envois attendent sur le disque dur et partent dès que la console est en
ligne.

**Peut-il compter le temps de jeu d’avant son installation ?**
Non. La PS3 ne conserve aucun historique du temps de jeu : seuls les jeux lancés
pendant que le plugin tourne sont comptés.

**Qu’envoie-t-il ?**
Le title ID et le nom du jeu, le début, la fin et la durée de chaque session,
les trophées débloqués avec leur heure d’obtention, le nom du profil de la
console, la version du firmware, de HEN ou de Cobra, la version du plugin, le nom
de la console et un identifiant anonyme de la console, un hachage de son PSID.
Le PSID lui-même n’est jamais envoyé, et l’IDPS n’est pas lu. Tant que la
console n’est pas associée, seule la demande de code est envoyée.

**Comment le désinstaller ?**
Ouvrez **gowithme.club**, appuyez sur R1 pour ouvrir « Paramètres », puis
choisissez **Supprimer le suivi**. Sa ligne est retirée du fichier
`autoexec.bat` ; le reste du fichier est conservé. Pour dissocier la console,
déconnectez-la dans vos paramètres sur gowithme.club. Si le XMB ne démarre pas
après un redémarrage, consultez [docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md)
(en anglais).

## Compiler à partir des sources

Le plugin et l’installateur sont tous deux compilés avec le Cell SDK 4.75 de
Sony : la chaîne d’outils libre PSL1GHT ne sait pas compiler de PRX. Le SDK est
propriétaire et n’est pas fourni.

```bash
make test-host       # tests sur l’ordinateur, sans console
make vm              # VM x86_64 avec le Cell SDK de sdk/cell
make signing-tools   # scetool, compilé à partir des sources
make sprx            # le plugin
make pkg             # l’installateur avec le plugin intégré
```

## Autres plateformes

- **Consoles modifiées :** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Comptes officiels :** PlayStation · Steam · Xbox · Nintendo · Discord, sur [gowithme.club](https://gowithme.club)

## Assistance

[Assistance sur Telegram](https://t.me/gowithme_club_support) ·
[Issues sur GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
les pull requests sont les bienvenues.

## Licence

[MIT](../../LICENSE).

Homebrew non officiel, ni affilié à Sony Interactive Entertainment, ni approuvé
par cette société. PlayStation et PS3 sont des marques de leurs propriétaires
respectifs.
