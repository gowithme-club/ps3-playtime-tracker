<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: todo o teu historial de jogos num só perfil, de consolas PS5, PS3 e Switch modificadas e de contas oficiais PlayStation, Steam, Xbox e Nintendo" width="100%"></a>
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
  <b>Português (Portugal)</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Versão mais recente" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 com HEN ou CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licença MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Um rastreador de tempo de jogo homebrew, de código aberto, para a PS3 com PS3HEN
ou firmware personalizado. Regista o tempo de jogo, as sessões de jogo, as horas
jogadas e os troféus e sincroniza-os com o teu perfil no
[gowithme.club](https://gowithme.club). Não precisas de conta PSN. Um único
pacote de instalação configura tudo e vincula a consola através de um código QR.

**Requisitos:** uma PS3 com CFW, ou com HFW e PS3HEN, com o webMAN instalado, e uma conta gratuita no gowithme.club.<br>
**Testado em:** 4.86–4.93 HFW com PS3HEN 3.0.3–3.6.0, CFW com Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Um perfil no gowithme.club com jogos de PS3: 128 horas de jogo e as horas jogadas em cada jogo" width="100%">
</p>

## Funcionalidades

- Cada sessão de jogo com o início, o fim e a duração, em jogos em disco, instalados no HDD e da PSN.
- Troféus lidos do perfil na consola, sem PSN.
- Estado «a jogar agora» em tempo real no teu perfil; o XMB mostra quanto tempo jogaste.
- Os dados ficam em fila de espera no HDD, mesmo sem ligação ou com a consola desligada; se desligares a consola a meio de um jogo, a sessão interrompida é guardada.
- Arranca com a consola e funciona em segundo plano.
- Notificações e instalador em 19 idiomas, no idioma da consola.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Estatísticas de PS3 do mesmo perfil: horas, jogos, troféus e platinas, um calendário de atividade, recordes e horas por mês" width="100%">
</p>

## Instalação

1. Transfere `gowithme.club_v<version>.pkg` da
   [versão mais recente](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   e instala-o com o **Package Manager** na coluna Jogo (Game), a partir da raiz
   de uma pen USB ou de `/dev_hdd0/packages`.
2. Abre **gowithme.club** na coluna Rede (Network) e escolhe
   **Vincular esta PS3**. O instalador configura o plugin e mostra um código de
   seis dígitos com um código QR.
3. Lê o código QR com o telemóvel, ou introduz o código em
   [gowithme.club/ps3](https://gowithme.club/ps3). Inicia sessão com Google,
   Telegram ou Discord; no primeiro início de sessão é criada uma conta nova. O
   plugin arranca de imediato, sem reiniciar.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="O instalador na consola: «Link this console», um código de seis dígitos e um código QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="O instalador depois da vinculação: «Console linked» e um código QR do perfil" width="49%">
</p>

Sem FTP nem ficheiro de configuração para escrever. Para atualizar, abre
**gowithme.club** e escolhe **Atualizar** quando ele propuser uma nova versão;
não é preciso reiniciar. Uma versão anterior à 1.3.0 atualiza-se manualmente:
instala o novo `gowithme.club_v<version>.pkg` por cima do antigo e abre-o. As
definições e as sessões por enviar são mantidas. Mais ajuda:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (em inglês).

## Perguntas frequentes

**Como registar o tempo de jogo numa PS3 com HEN ou CFW?**
Instala o `gowithme.club_v<version>.pkg`, abre-o e vincula a consola com o código que
aparece. As sessões, as horas e os troféus aparecem depois no teu perfil.

**Preciso de uma conta PSN?**
Não. Os troféus são lidos do perfil na consola.

**Sincroniza os troféus com a PSN?**
Não. Lê os troféus do perfil na consola e envia-os para o gowithme.club, não
para a PSN.

**Funciona com o PS3HEN?**
Sim. Foi testado em HFW 4.86–4.93 com PS3HEN 3.0.3–3.6.0. Com CFW funciona da mesma forma.

**Arranca sozinho?**
Sim. A vinculação adiciona o plugin a `/dev_hdd0/autoexec.bat`, que o webMAN
executa no arranque; as outras linhas desse ficheiro ficam como estão. Com o
HEN, o plugin arranca assim que o HEN é ativado.

**Ficou instalado? Está a funcionar?**
Volta a abrir **gowithme.club** na coluna Rede: indica se o plugin está em
execução e se a consola está vinculada.

**Várias pessoas partilham a mesma PS3. Há algum problema?**
Não. Cada perfil da consola é vinculado em separado e tem as suas próprias
estatísticas: abre **gowithme.club** nesse perfil e introduz o código dele em
[gowithme.club/ps3](https://gowithme.club/ps3).

**Funciona sem internet?**
Sim. Os dados ficam à espera no HDD e são enviados quando a consola voltar a
ter ligação.

**Consegue contar o tempo de jogo anterior à instalação?**
Não. A PS3 não guarda historial do tempo de jogo, por isso só contam os jogos
jogados com o plugin em execução.

**O que é enviado?**
O title ID e o nome do jogo, quando começou e terminou cada sessão e quanto
durou, os troféus desbloqueados com a data e a hora de cada um, o nome do perfil
da consola, a versão do firmware, do HEN ou do Cobra, a versão do plugin, o nome
da consola e um identificador anónimo da consola, que é um hash do seu PSID. O
PSID em si nunca é enviado e o IDPS não é lido. Até a consola ser vinculada, só
é enviado o pedido de um código.

**Como o removo?**
Abre **gowithme.club**, prime R1 (Definições) e depois escolhe
**Remover o rastreador**. A linha do plugin sai do `autoexec.bat`; o resto do
ficheiro fica como está. Para desvincular a consola, termina a ligação nas tuas
definições do gowithme.club. Se o XMB não arrancar depois de reiniciar, consulta
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (em inglês).

## Compilar a partir do código-fonte

Tanto o plugin como o instalador são compilados com o Cell SDK 4.75 da Sony: a
toolchain aberta PSL1GHT não consegue compilar um PRX. O SDK é proprietário e
não está incluído.

```bash
make test-host       # testes no computador, sem consola
make vm              # VM x86_64 com o Cell SDK de sdk/cell
make signing-tools   # scetool, compilado a partir do código-fonte
make sprx            # o plugin
make pkg             # o instalador com o plugin incluído
```

## Outras plataformas

- **Consolas modificadas:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Contas oficiais:** PlayStation · Steam · Xbox · Nintendo · Discord, no [gowithme.club](https://gowithme.club)

## Suporte

[Suporte no Telegram](https://t.me/gowithme_club_support) ·
[GitHub Issues](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
os pull requests são bem-vindos.

## Licença

[MIT](../../LICENSE).

Homebrew não oficial, sem qualquer afiliação nem aprovação da Sony Interactive
Entertainment. PlayStation e PS3 são marcas comerciais dos respetivos
proprietários.
