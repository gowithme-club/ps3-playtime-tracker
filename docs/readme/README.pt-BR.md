<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: todo o seu histórico de jogos em um só perfil, de consoles PS5, PS3 e Switch modificados e de contas oficiais PlayStation, Steam, Xbox e Nintendo" width="100%"></a>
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
  <b>Português (Brasil)</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Última versão" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 com HEN ou CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licença MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Rastreador de tempo de jogo homebrew e de código aberto para PS3 com PS3HEN ou
custom firmware. Ele registra o tempo de jogo, as sessões de jogo, as horas
jogadas e os troféus e sincroniza tudo com o seu perfil no
[gowithme.club](https://gowithme.club). Não é preciso ter conta na PSN. Um único
pacote de instalação configura tudo e vincula o console por um código QR.

**Requisitos:** um PS3 com CFW, ou com HFW e PS3HEN, com o webMAN instalado, além de uma conta gratuita no gowithme.club.<br>
**Testado em:** 4.86–4.93 HFW com PS3HEN 3.0.3–3.6.0, CFW com Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Um perfil no gowithme.club com os jogos de PS3: 128 horas de tempo de jogo e as horas jogadas em cada jogo" width="100%">
</p>

## Recursos

- Cada sessão de jogo com início, fim e duração, para jogos em disco, no HDD e da PSN.
- Troféus lidos do perfil no console, sem PSN.
- Status “jogando agora” em tempo real no seu perfil; o XMB mostra quanto tempo você jogou.
- Os dados ficam em fila no HDD e não se perdem sem internet nem com o console desligado; uma sessão interrompida porque o console foi desligado no meio do jogo é mantida.
- Inicia junto com o console e roda em segundo plano.
- Notificações e instalador em 19 idiomas, no idioma do console.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="As estatísticas do mesmo perfil no PS3: horas, jogos, troféus e platinas, um calendário de atividade, recordes e horas por mês" width="100%">
</p>

## Instalação

1. Baixe `gowithme.club_v<version>.pkg` da
   [versão mais recente](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   e instale-o com o **Package Manager** na coluna Jogo (Game), a partir da raiz
   de um pendrive ou de `/dev_hdd0/packages`.
2. Abra **gowithme.club** na coluna Rede e escolha **Vincular este PS3**. O
   instalador instala o plugin e mostra um código de seis dígitos com um código
   QR.
3. Escaneie o código QR com o celular ou digite o código em
   [gowithme.club/ps3](https://gowithme.club/ps3). Entre com Google, Telegram
   ou Discord; a conta é criada no primeiro acesso. O plugin inicia na hora, sem
   reiniciar o console.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="O instalador no console: “Link this console”, um código de seis dígitos e um código QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="O instalador depois da vinculação: “Console linked” e um código QR do perfil" width="49%">
</p>

Sem FTP e sem arquivo de configuração para escrever. Para atualizar, abra
**gowithme.club** e escolha **Atualizar** quando ele oferecer uma versão nova;
não é preciso reiniciar. Uma versão anterior à 1.3.0 é atualizada manualmente:
instale o novo `gowithme.club_v<version>.pkg` por cima do antigo e abra-o. As
configurações e as sessões ainda não enviadas são mantidas. Mais ajuda:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (em inglês).

## Perguntas frequentes

**Como registrar o tempo de jogo em um PS3 com HEN ou CFW?**
Instale o `gowithme.club_v<version>.pkg`, abra-o e vincule o console com o código que ele
mostra. As sessões, as horas e os troféus passam a aparecer no seu perfil.

**Preciso de uma conta PSN?**
Não. Os troféus são lidos do perfil no console.

**Ele sincroniza os troféus com a PSN?**
Não. Ele lê os troféus do perfil no console e os envia para o gowithme.club, não
para a PSN.

**Funciona com PS3HEN?**
Sim. Foi testado no 4.86–4.93 HFW com PS3HEN 3.0.3–3.6.0. Com CFW funciona do mesmo jeito.

**Ele inicia sozinho?**
Sim. A vinculação adiciona o plugin ao `/dev_hdd0/autoexec.bat`, que o webMAN
executa na inicialização; as outras linhas desse arquivo continuam como estão.
No HEN, o plugin inicia assim que o HEN é ativado.

**Foi instalado? Está rodando?**
Abra **gowithme.club** na coluna Rede (Network) de novo: ele informa se o plugin
está rodando e se o console está vinculado.

**Várias pessoas usam o mesmo PS3. Tem problema?**
Não. Cada perfil do console é vinculado separadamente e tem as próprias
estatísticas: abra **gowithme.club** nesse perfil e digite o código dele em
[gowithme.club/ps3](https://gowithme.club/ps3).

**Funciona offline?**
Sim. Os dados aguardam no HDD e são enviados quando o console volta a ficar
online.

**Ele conta o tempo de jogo de antes da instalação?**
Não. O PS3 não guarda histórico de tempo de jogo, então só contam os jogos
jogados com o plugin rodando.

**O que ele envia?**
O title ID e o nome do jogo, quando cada sessão começou e terminou e quanto
durou, os troféus desbloqueados com seus horários, o nome do perfil do console,
a versão do firmware, do HEN ou do Cobra, a versão do plugin, o nome do console
e um identificador anônimo do console, que é um hash do PSID. O PSID em si nunca
é enviado, e o IDPS não é lido. Até o console ser vinculado, nada é enviado além
do pedido de um código.

**Como removo?**
Abra **gowithme.club**, pressione R1 (Configurações) e depois escolha
**Remover o rastreador**. A linha dele sai do `autoexec.bat`; o resto do arquivo
continua igual. Para desvincular o console, desconecte-o nas suas configurações
do gowithme.club. Se o XMB não iniciar depois de reiniciar, consulte
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (em inglês).

## Compilar a partir do código-fonte

Tanto o plugin quanto o instalador são compilados com o Cell SDK 4.75 da Sony:
o toolchain aberto PSL1GHT não consegue compilar um PRX. O SDK é proprietário e
não está incluído.

```bash
make test-host       # testes no computador, sem console
make vm              # VM x86_64 com o Cell SDK de sdk/cell
make signing-tools   # scetool, compilado a partir do código-fonte
make sprx            # o plugin
make pkg             # o instalador com o plugin dentro
```

## Outras plataformas

- **Consoles modificados:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Contas oficiais:** PlayStation · Steam · Xbox · Nintendo · Discord, no [gowithme.club](https://gowithme.club)

## Suporte

[Suporte no Telegram](https://t.me/gowithme_club_support) ·
[Issues no GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
pull requests são bem-vindos.

## Licença

[MIT](../../LICENSE).

Homebrew não oficial, não afiliado à Sony Interactive Entertainment nem endossado
por ela. PlayStation e PS3 são marcas comerciais de seus respectivos
proprietários.
