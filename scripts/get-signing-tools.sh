#!/bin/sh
# Prepares .sprx signing: builds scetool from source and fetches the keys.
#
# The keys and curves come from the public webMAN MOD repository (GPLv3). They
# are not put into our repository: vendor/ is in .gitignore, and the build
# stays reproducible.
#
# The prebuilt scetool.exe from webMAN is deliberately not used: it is built for
# Cygwin and needs cygwin1.dll/cygz.dll, which are not there. The sources are
# self-contained (own aes, sha1, ec, ecdsa) and need only zlib externally, so
# building natively is simpler and does not need wine.
#
#   ./scripts/get-signing-tools.sh
set -eu

DEST="${1:-vendor}"
RAW="https://raw.githubusercontent.com/aldostools/webMAN-MOD/master"
SRC_URL="https://github.com/Zarh/scetool/archive/refs/heads/master.tar.gz"

mkdir -p "$DEST/data"

echo "== keys (webMAN MOD) =="
for f in keys ldr_curves vsh_curves; do
	curl -sSfL -o "$DEST/data/$f" "$RAW/data/$f"
	printf '  %-12s %s bytes\n' "$f" "$(wc -c < "$DEST/data/$f" | tr -d ' ')"
done

echo "== scetool =="
if [ ! -d "$DEST/scetool-src" ]; then
	mkdir -p "$DEST/scetool-src"
	curl -sSfL "$SRC_URL" | tar xz -C "$DEST/scetool-src" --strip-components=1
fi

# -static from their makefile does not work on macOS.
( cd "$DEST/scetool-src" && make CC=cc LDFLAGS="-lz" >/dev/null 2>&1 )

"$DEST/scetool-src/scetool" 2>&1 | head -1

echo
echo "Done: $DEST"
