CELL_SDK_HOST ?= $(CURDIR)/sdk/cell
VM_PROJECT_DIR ?= $(CURDIR)
SDK_IMAGE     := ps3-playtime-cellsdk

# The version lives in plugin/version.h and goes into the artifact name from there.
VERSION       := $(shell sed -n 's/.*GOWITHME_VERSION "\(.*\)".*/\1/p' plugin/version.h)

# Run only on a real x86_64: under user-mode emulation wine cannot start the
# win32 compiler. On Apple Silicon:
#   colima start --profile x86 --arch x86_64 --vm-type qemu
DOCKER_SDK := docker run --rm \
	-v $(CURDIR):/src \
	-v $(CELL_SDK_HOST):/opt/cell-win:ro \
	$(SDK_IMAGE)

.PHONY: sdk-image sdk-check sprx pkg preview sdk-shell test test-host vm vm-shell signing-tools

# Tests that need neither a PS3 nor the Cell SDK: they run natively on the host.
test: test-host

test-host:
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_game_detect_test tests/game_detect_test.c
	@/tmp/gowithme_game_detect_test && echo "game detection: OK"
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_record_test tests/record_test.c
	@/tmp/gowithme_record_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_http_test tests/http_test.c
	@/tmp/gowithme_http_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_clock_test tests/clock_test.c
	@/tmp/gowithme_clock_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_trophy_test tests/trophy_test.c
	@/tmp/gowithme_trophy_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_trophy_cache_test tests/trophy_cache_test.c
	@/tmp/gowithme_trophy_cache_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_offline_time_test tests/offline_time_test.c
	@/tmp/gowithme_offline_time_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_msg_test tests/msg_test.c
	@/tmp/gowithme_msg_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -Iinstaller/app -Iinstaller/third_party -o /tmp/gowithme_lang_test tests/lang_test.c
	@/tmp/gowithme_lang_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_xreg_test tests/xreg_test.c
	@/tmp/gowithme_xreg_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_config_test tests/config_test.c
	@/tmp/gowithme_config_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_autostart_test tests/autostart_test.c
	@/tmp/gowithme_autostart_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_checkpoint_test tests/checkpoint_test.c
	@/tmp/gowithme_checkpoint_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_system_test tests/system_test.c
	@/tmp/gowithme_system_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_reply_test tests/reply_test.c
	@/tmp/gowithme_reply_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -o /tmp/gowithme_console_id_test tests/console_id_test.c
	@/tmp/gowithme_console_id_test
	@cc -std=gnu99 -Wall -Wextra -Iplugin -Iinstaller/app -o /tmp/gowithme_bodies_test tests/bodies_test.c
	@/tmp/gowithme_bodies_test

# Plugin build environment: an x86_64 VM with wine and the Cell SDK.
vm:
	./scripts/vm-setup.sh

# Signing tools: scetool from source plus the keys.
signing-tools:
	./scripts/get-signing-tools.sh

# Signing arguments: the same ones webMAN uses for its vsh plugins.
SCETOOL       := vendor/scetool-src/scetool
SCETOOL_FLAGS := -0 SELF -1 TRUE -s FALSE -2 0A -3 1070000052000001 -4 01000002 \
                 -5 APP -6 0003004000000000 -A 0001000000000000 \
                 --self-ctrl-flags 4000000000000000000000000000000000000000000000000000000000000002

# Compilation runs in the VM (it needs the SDK's win32 compiler); signing runs on
# the host with the native scetool. The project directory is mounted into the VM,
# so the artifacts appear here too.
# The previous .prx is deleted first: the compiler output goes through a filter
# that swallows the exit code, and without this a failed build would sign the old file.
sprx:
	@rm -f plugin/gowithme_club.prx plugin/gowithme_club.sprx
	colima ssh --profile x86 -- sh -c '\
		cd $(VM_PROJECT_DIR)/plugin && \
		export CELL_SDK=/opt/cell PATH=/opt/cell/host-linux/bin:/opt/cell/host-linux/ppu/bin:$$PATH && \
		make' 2>&1 | grep -viE 'fixme:|winediag|wine: created|has been updated'
	@test -f plugin/gowithme_club.prx || { echo "build failed: nothing to sign"; exit 1; }
	@test -x $(SCETOOL) || { echo "scetool is missing: run make signing-tools"; exit 1; }
	@cd plugin && ln -sfn ../vendor/data data && \
		../$(SCETOOL) $(SCETOOL_FLAGS) -e gowithme_club.prx gowithme_club.sprx | tail -2
	@mkdir -p dist && cp plugin/gowithme_club.sprx dist/gowithme.club_v$(VERSION).sprx
	@ls -la plugin/gowithme_club.prx dist/gowithme.club_v$(VERSION).sprx

vm-shell:
	colima ssh --profile x86

# The installer with the plugin inside: dist/gowithme.club_v<version>.pkg. Built
# in the same VM and signed with the same scetool (installer/build.sh).
pkg: sprx
	installer/build.sh

# Installer screens on a computer, without a console: PPM snapshots in Russian
# and English, or in the LANGS named, in dist/preview. FONTS is the dev_flash/data/font directory from a
# console or from RPCS3:
#   make preview FONTS=<directory> [LANGS="ja zh-Hans"]
LANGS ?= ru en
preview:
	@test -n "$(FONTS)" || { echo "set the firmware fonts: make preview FONTS=<dev_flash/data/font>"; exit 1; }
	@mkdir -p dist/preview
	@cc -std=gnu99 -O2 -Wall -Wno-unused-function -Iinstaller/third_party -Iinstaller/app -Iplugin \
		installer/app/preview.c installer/app/canvas.c installer/app/screens.c \
		installer/third_party/qrcodegen.c -lm -o dist/preview/preview
	dist/preview/preview "$(FONTS)" installer/assets dist/preview 1920 1080 $(LANGS)

# An image with the Cell SDK under wine, for those with a real x86_64 Linux.
# It does not work on Apple Silicon.
sdk-image:
	docker build --platform linux/amd64 -f docker/Dockerfile.cellsdk -t $(SDK_IMAGE) docker/

sdk-check:
	$(DOCKER_SDK) sh -c 'ppu-lv2-gcc --version | head -2'

sdk-shell:
	docker run --rm -it -v $(CURDIR):/src -v $(CELL_SDK_HOST):/opt/cell-win:ro $(SDK_IMAGE)
