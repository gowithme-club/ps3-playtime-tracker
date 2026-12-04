#!/bin/sh
# Пакет установщика от исходника: сборка в виртуалке, подпись, PARAM.SFO,
# упаковка вместе с плагином и сверка того, что получилось.
#
#   make sprx && installer/build.sh
#
# Подпись — та, с которой программа из нашего пакета запускается на PS3HEN:
# ревизия ключа 04 без секций программы в подписи, флаги управления и
# возможностей как у make_self_npdrm из PSL1GHT.
#
# Нужны: виртуалка с Cell SDK (make vm), scetool с ключами (make signing-tools)
# и собранный плагин (make sprx).
set -eu

TITLE_ID=GOWITHME0

ROOT=$(cd "$(dirname "$0")/.." && pwd)
APP=$ROOT/installer/app
TOOLS=$ROOT/installer/tools
VERSION=$(sed -n 's/.*GOWITHME_VERSION "\(.*\)".*/\1/p' "$ROOT/plugin/version.h")
OUT=$ROOT/dist/installer
STAGE=$OUT/stage
CID=UP0001-${TITLE_ID}_00-0000000000000000
PKG=$ROOT/dist/gowithme.club-$VERSION.pkg
PLUGIN=$ROOT/plugin/gowithme_club.sprx
SCETOOL=$ROOT/vendor/scetool-src/scetool

quiet() { grep -viE 'fixme:|winediag|wine: created|has been updated|warning:|In function|At top level' || true; }

test -f "$PLUGIN" || { echo "нет плагина — сделай: make sprx"; exit 1; }

# Сборка и снятие отладочных сведений: в них пути с машины сборки. Прошлые
# файлы стираются внутри виртуалки: стёртое снаружи она какое-то время ещё
# видит и считает сборку готовой.
colima ssh --profile x86 -- sh -c "
	cd $APP &&
	export CELL_SDK=/opt/cell PATH=/opt/cell/host-linux/bin:/opt/cell/host-linux/ppu/bin:\$PATH &&
	rm -rf objs installer.elf installer.stripped.elf &&
	make TITLE_ID=$TITLE_ID && ppu-lv2-strip -s installer.elf -o installer.stripped.elf && sync" 2>&1 | quiet
test -f "$APP/installer.stripped.elf" || { echo "сборка не удалась"; exit 1; }

# Пути вида /home/… в программе есть всегда: это сообщения библиотеки C из
# SDK. Старые имена плагина (gwm.sprx, gwm.cfg, /dev_hdd0/tmp/gwm) остаются
# намеренно: плагин 1.1.0 переносит по ним прежнюю установку (plugin/migrate.h).
for f in "$APP/installer.stripped.elf" "$PLUGIN"; do
	if strings -a "$f" | grep -vE '/dev_hdd0/(plugins/gwm\.(sprx|cfg)|tmp/gwm)' |
	   grep -iE "/Users/|$(id -un)|gwm|[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}\.[0-9]{1,3}"; then
		echo "в $(basename "$f") остались строки, которых там быть не должно"; exit 1
	fi
done

rm -rf "$STAGE" && mkdir -p "$STAGE/USRDIR"
ln -sfn "$ROOT/vendor/data" "$OUT/data"

(cd "$OUT" && "$SCETOOL" --sce-type=SELF --compress-data=TRUE \
	--skip-sections=TRUE --key-revision=04 --self-add-shdrs=TRUE \
	--self-auth-id=1010000001000003 --self-vendor-id=01000002 --self-type=NPDRM \
	--self-app-version=0001000000000000 --self-fw-version=0003004000000000 \
	--self-ctrl-flags=4000000000000000000000000000000000000000000000000000000000000002 \
	--self-cap-flags=00000000000000000000000000000000000000000000003B0000000100002000 \
	--np-license-type=FREE --np-content-id="$CID" --np-app-type=EXEC --np-real-fname=EBOOT.BIN \
	--encrypt "$APP/installer.stripped.elf" "$STAGE/USRDIR/EBOOT.BIN" | tail -1)

APP_VER=$(echo "$VERSION" | awk -F. '{printf "%02d.%d%d", $1, $2, $3}')
python3 "$TOOLS/sfo.py" make "$STAGE/PARAM.SFO" "TITLE_ID=$TITLE_ID" "TITLE=gowithme.club" "APP_VER=$APP_VER"
cp "$ROOT/installer/assets/ICON0.PNG" "$ROOT/installer/assets/PIC1.PNG" "$STAGE/"
cp "$ROOT/installer/assets/"*.rgba "$STAGE/USRDIR/"
cp "$PLUGIN" "$STAGE/USRDIR/gowithme.club.sprx"

python3 "$TOOLS/pkg.py" build "$CID" "$STAGE" "$PKG"

# Сверка: подпись расшифровывается обратно в ту же программу, пакет
# разбирается и отдаёт те же файлы.
rm -f "$OUT/back.elf"
(cd "$OUT" && "$SCETOOL" -d "$STAGE/USRDIR/EBOOT.BIN" "$OUT/back.elf" > /dev/null)
python3 "$TOOLS/elf_same.py" "$APP/installer.stripped.elf" "$OUT/back.elf"
python3 "$TOOLS/pkg.py" check "$PKG" "$STAGE"
ls -l "$PKG" | awk '{print "   " $5 " байт  " $9}'
