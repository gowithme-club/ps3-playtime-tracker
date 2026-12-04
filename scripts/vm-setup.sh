#!/bin/sh
# Build environment for the VSH plugin on Apple Silicon.
#
# Why a VM. The Cell SDK compiler is a win32 binary with its relocations stripped,
# so it must load at ImageBase=0x400000. Under user-mode emulation (Rosetta, qemu-user,
# docker with --platform) that address is taken by the emulator itself, and wine
# fails with STATUS_CONFLICTING_ADDRESSES. In a full x86_64 VM the guest kernel
# manages the address space itself, so there is no conflict.
#
# Host requirements: colima, qemu, lima-additional-guestagents (brew).
#
#   ./scripts/vm-setup.sh
set -eu

PROFILE=x86
SDK_HOST="${CELL_SDK_HOST:-$(cd "$(dirname "$0")/.." && pwd)/sdk/cell}"
# The same path as wine sees it: drive Z: is the filesystem root.
SDK_WIN="Z:$(printf '%s' "$SDK_HOST" | tr '/' '\\')"

[ -d "$SDK_HOST/host-win32" ] || {
	echo "Cell SDK not found in $SDK_HOST (see the Cell SDK section of docs/DEVELOPMENT.md)" >&2
	exit 1
}

if ! colima list 2>/dev/null | awk -v p="$PROFILE" '$1==p && $2=="Running"{f=1} END{exit !f}'; then
	echo "== starting the x86_64 VM (the first start is slow: it is emulation) =="
	colima start --profile "$PROFILE" --arch x86_64 --vm-type qemu \
		--cpu 4 --memory 6 --disk 40
fi

echo "== installing wine in the VM =="
colima ssh --profile "$PROFILE" -- sudo sh -c '
	export DEBIAN_FRONTEND=noninteractive
	if ! command -v wine >/dev/null 2>&1; then
		dpkg --add-architecture i386
		apt-get update -qq
		apt-get install -y -qq --no-install-recommends wine wine32:i386 make
	fi
	wine --version'

echo "== configuring the SDK =="
colima ssh --profile "$PROFILE" -- sudo sh -c "
	set -eu
	SDK='$SDK_HOST'

	# wine returns paths in lower case (z:/users/...) and Linux is case-sensitive:
	# without this link the compiler cannot find even its own headers.
	[ -e /users ] || ln -s /Users /users

	# On Linux sdk.makedef.mk looks for host-linux with binaries without an extension.
	# We build such a directory out of shell wrappers around the .exe files.
	mkdir -p /opt/cell/host-linux/bin /opt/cell/host-linux/ppu/bin
	ln -sfn \$SDK/target /opt/cell/target
	ln -sfn \$SDK/samples /opt/cell/samples

	# WINEPATH lets gcc find ppu-lv2-prx-libgen and its other tools:
	# it looks for them on the Windows PATH inside wine, not on the host PATH.
	WP='$SDK_WIN\\host-win32\\ppu\\bin;$SDK_WIN\\host-win32\\bin'

	wrap() {
		for e in \"\$1\"/*.exe; do
			[ -e \"\$e\" ] || continue
			n=\$(basename \"\$e\" .exe)
			{
				printf '#!/bin/sh\n'
				printf 'export WINEDEBUG=-all\n'
				printf 'export WINEPREFIX=\"\${WINEPREFIX:-\$HOME/.wine}\"\n'
				printf 'export WINEPATH=\"%s\"\n' \"\$WP\"
				printf 'exec wine \"%s\" \"\$@\"\n' \"\$e\"
			} > \"\$2/\$n\"
			chmod +x \"\$2/\$n\"
		done
	}

	wrap \$SDK/host-win32/bin     /opt/cell/host-linux/bin
	wrap \$SDK/host-win32/ppu/bin /opt/cell/host-linux/ppu/bin
	echo \"wrappers: \$(ls /opt/cell/host-linux/bin /opt/cell/host-linux/ppu/bin | wc -l)\"
"

echo "== check =="
colima ssh --profile "$PROFILE" -- sh -c '
	export PATH=/opt/cell/host-linux/ppu/bin:$PATH
	ppu-lv2-gcc --version 2>/dev/null | head -1'

echo
echo "Done. Build: make sprx"
