#!/bin/sh
# Adapter between the Cell SDK's win32 binaries and its own build system.
#
# sdk.makedef.mk picks the host by `uname`: on Linux it looks in $(CELL_SDK)/host-linux
# and expects executables without an extension. The SDK installer has no such
# builds, only host-win32. So on top of the mounted SDK we build our own
# host-linux directory, where each .exe has a shell wrapper that calls it through wine.
#
# The original SDK is mounted read-only and is not changed.
set -eu

SDK_WIN="${CELL_SDK_WIN:-/opt/cell-win}"
OUT="${CELL_SDK:-/opt/cell}"

[ -d "$SDK_WIN/host-win32" ] || {
	echo "Cell SDK is not mounted: $SDK_WIN/host-win32 is missing" >&2
	echo "run with -v \$PWD/sdk/cell:$SDK_WIN:ro" >&2
	exit 1
}

mkdir -p "$OUT/host-linux/bin" "$OUT/host-linux/ppu/bin"
ln -sfn "$SDK_WIN/target"  "$OUT/target"
[ -d "$SDK_WIN/samples" ] && ln -sfn "$SDK_WIN/samples" "$OUT/samples"

wrap_dir() {
	src="$1"; dst="$2"
	[ -d "$src" ] || return 0
	for exe in "$src"/*.exe; do
		[ -e "$exe" ] || continue
		name=$(basename "$exe" .exe)
		printf '#!/bin/sh\nexec wine "%s" "$@"\n' "$exe" > "$dst/$name"
		chmod +x "$dst/$name"
	done
}

wrap_dir "$SDK_WIN/host-win32/bin"     "$OUT/host-linux/bin"
wrap_dir "$SDK_WIN/host-win32/ppu/bin" "$OUT/host-linux/ppu/bin"

export CELL_SDK="$OUT"
export PATH="$OUT/host-linux/bin:$OUT/host-linux/ppu/bin:$PATH"

exec "$@"
