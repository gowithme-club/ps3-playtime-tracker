<p align="center">
  <a href="https://gowithme.club"><img src="../../.github/assets/banner.png" alt="PS3 Playtime Tracker. gowithme.club: todo tu historial de juego en un solo perfil, de consolas PS5, PS3 y Switch modificadas y de cuentas oficiales de PlayStation, Steam, Xbox y Nintendo" width="100%"></a>
</p>

<p align="center">
  <a href="../../README.md">English</a> ·
  <a href="README.ru.md" lang="ru">Русский</a> ·
  <a href="README.ja.md" lang="ja">日本語</a> ·
  <a href="README.fr.md" lang="fr">Français</a> ·
  <b>Español</b> ·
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
  <a href="https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest"><img alt="Última versión" src="https://img.shields.io/github/v/release/gowithme-club/ps3-playtime-tracker?style=flat-square&labelColor=131C16&color=C7F547&label=release"></a>
  <img alt="PS3 con HEN o CFW" src="https://img.shields.io/badge/PS3-HEN%20%7C%20CFW-C7F547?style=flat-square&labelColor=131C16">
  <a href="../../LICENSE"><img alt="Licencia MIT" src="https://img.shields.io/badge/license-MIT-C7F547?style=flat-square&labelColor=131C16"></a>
</p>

# PS3 Playtime Tracker

Tracker homebrew de código abierto para PS3 con PS3HEN o firmware
personalizado. Registra el tiempo de juego, las sesiones de juego, las horas
jugadas y los trofeos, y los sincroniza con tu perfil de
[gowithme.club](https://gowithme.club). No necesitas cuenta de PSN. Un único
paquete de instalación lo configura todo y vincula la consola mediante un
código QR.

**Requisitos:** una PS3 con CFW, o con HFW y PS3HEN, que tenga webMAN instalado, y una cuenta gratuita de gowithme.club.<br>
**Probado en:** 4.86–4.93 HFW con PS3HEN 3.0.3–3.6.0, CFW con Cobra 8.2–8.5.

<p align="center">
  <img src="../../.github/assets/profile.png" alt="Un perfil de gowithme.club con sus juegos de PS3: 128 horas de juego y las horas jugadas en cada juego" width="100%">
</p>

## Funciones

- Cada sesión de juego con su inicio, su fin y su duración, en juegos en disco, instalados en el disco duro y de PSN.
- Trofeos leídos del perfil de la consola, sin PSN.
- Estado «jugando ahora» en directo en tu perfil; el XMB muestra cuánto tiempo has jugado.
- Los datos esperan en cola en el disco duro y no se pierden aunque la consola esté sin conexión o apagada; si apagas la consola en mitad de una partida, la sesión interrumpida se conserva.
- Se inicia con la consola y funciona en segundo plano.
- Notificaciones e instalador en 19 idiomas, en el idioma de la consola.

<p align="center">
  <img src="../../.github/assets/profile-stats.png" alt="Estadísticas de PS3 del mismo perfil: horas, juegos, trofeos y platinos, un calendario de actividad, récords y horas por mes" width="100%">
</p>

## Instalación

1. Descarga `gowithme.club_v<version>.pkg` de la
   [última versión](https://github.com/gowithme-club/ps3-playtime-tracker/releases/latest)
   e instálalo con **Package Manager** en la columna Juego, desde la raíz de
   una memoria USB o desde `/dev_hdd0/packages`.
2. Abre **gowithme.club** en la columna Red y elige **Vincular esta PS3**. El
   instalador configura el plugin y muestra un código de seis dígitos con un
   código QR.
3. Escanea el código QR con tu teléfono o escribe el código en
   [gowithme.club/ps3](https://gowithme.club/ps3). Inicia sesión con Google,
   Telegram o Discord; la cuenta se crea al iniciar sesión por primera vez. El
   plugin se inicia enseguida, sin reiniciar.

<p align="center">
  <img src="../../.github/assets/installer-pairing.png" alt="El instalador en la consola: «Link this console», un código de seis dígitos y un código QR" width="49%">
  <img src="../../.github/assets/installer-linked.png" alt="El instalador tras la vinculación: «skyrunner» y el código QR del perfil" width="49%">
</p>

Sin FTP ni archivos de configuración que escribir. Para actualizar, abre
**gowithme.club** y elige **Actualizar** cuando te ofrezca una versión nueva y
después reinicia la consola. Las versiones anteriores a la 1.3.0 se actualizan a
mano: instala el nuevo `gowithme.club_v<version>.pkg` sobre el anterior y
ábrelo. Se conservan los ajustes y las sesiones sin enviar. Más ayuda:
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (en inglés).

## Preguntas frecuentes

**¿Cómo registro el tiempo de juego en una PS3 con HEN o CFW?**
Instala `gowithme.club_v<version>.pkg`, ábrelo y vincula la consola con el código que
muestra. A partir de ahí, las sesiones, las horas y los trofeos aparecen en tu
perfil.

**¿Necesito una cuenta de PSN?**
No. Los trofeos se leen del perfil de la consola.

**¿Sincroniza los trofeos con PSN?**
No. Lee los trofeos del perfil de la consola y los envía a gowithme.club, no a
PSN.

**¿Funciona con PS3HEN?**
Sí. Se ha probado en 4.86–4.93 HFW con PS3HEN 3.0.3–3.6.0. Con CFW funciona igual.

**¿Se inicia solo?**
Sí. Al vincular la consola, el plugin se añade a `/dev_hdd0/autoexec.bat`, que
webMAN ejecuta al arrancar; el resto de líneas de ese archivo no se tocan. Con
HEN, el plugin se inicia en cuanto se activa HEN.

**¿Se ha instalado bien? ¿Está en ejecución?**
Vuelve a abrir **gowithme.club** en la columna Red: te dice si el plugin está
en ejecución y si la consola está vinculada.

**Varias personas comparten una misma PS3. ¿Es un problema?**
No. Cada perfil de la consola se vincula por separado y tiene sus propias
estadísticas: abre **gowithme.club** en ese perfil y escribe su código en
[gowithme.club/ps3](https://gowithme.club/ps3).

**¿Funciona sin conexión?**
Sí. Los datos esperan en el disco duro y se envían en cuanto la consola se
conecta.

**¿Puede contar el tiempo de juego de antes de instalarlo?**
No. La PS3 no guarda ningún historial de tiempo de juego, así que solo cuentan
las partidas jugadas con el plugin en ejecución.

**¿Qué envía?**
El title ID y el nombre del juego, cuándo empezó y terminó cada sesión y cuánto
duró, los trofeos desbloqueados con su fecha y hora, el nombre del perfil de la
consola, la versión del firmware, de HEN o de Cobra, la versión del plugin, el
nombre de la consola y un identificador anónimo de la consola, un hash de su
PSID. El PSID en sí nunca se envía, y el IDPS no se lee. Hasta que la consola
se vincula, solo se envía la solicitud de un código.

**¿Cómo lo desinstalo?**
Abre **gowithme.club**, pulsa R1 para ir a Ajustes y luego elige
**Eliminar el tracker**. Su línea desaparece de `autoexec.bat`; el resto del
archivo se queda como está. Para desvincular la consola, desconéctala en tus
ajustes de gowithme.club. Si el XMB no arranca después de reiniciar, consulta
[docs/TROUBLESHOOTING.md](../TROUBLESHOOTING.md) (en inglés).

## Compilar desde el código fuente

Tanto el plugin como el instalador se compilan con el Cell SDK 4.75 de Sony: la
toolchain abierta PSL1GHT no puede compilar un PRX. El SDK es propietario y no
se incluye.

```bash
make test-host       # pruebas en el host, sin consola
make vm              # VM x86_64 con el Cell SDK de sdk/cell
make signing-tools   # scetool, compilado desde el código fuente
make sprx            # el plugin
make pkg             # el instalador con el plugin dentro
```

## Otras plataformas

- **Consolas modificadas:** [PS5 Playtime Tracker](https://github.com/gowithme-club/ps5-playtime-tracker) · [Switch Playtime Tracker](https://github.com/gowithme-club/switch-playtime-tracker)
- **Cuentas oficiales:** PlayStation · Steam · Xbox · Nintendo · Discord, en [gowithme.club](https://gowithme.club)

## Soporte

[Soporte en Telegram](https://t.me/gowithme_club_support) ·
[Incidencias en GitHub](https://github.com/gowithme-club/ps3-playtime-tracker/issues) ·
se aceptan pull requests.

## Licencia

[MIT](../../LICENSE).

Homebrew no oficial, no afiliado a Sony Interactive Entertainment ni
respaldado por ella. PlayStation y PS3 son marcas comerciales de sus
respectivos propietarios.
