# Builds the VSH plugin. Runs inside the ps3-playtime-cellsdk image, where the win32 binaries
# of the Cell SDK are wrapped in wine (see docker/cellsdk-entrypoint.sh).
#
# The build scheme repeats webMAN MOD's: it has been proven there for years, and any difference
# in the CRT or flags shows up on the PS3 as a console freeze, not a compile error.

CELL_MK_DIR = $(CELL_SDK)/samples/mk
include $(CELL_MK_DIR)/sdk.makedef.mk

BUILD_TYPE = release

CRT_HEAD += $(shell ppu-lv2-gcc -print-file-name'='ecrti.o)
CRT_HEAD += $(shell ppu-lv2-gcc -print-file-name'='crtbegin.o)
CRT_TAIL += $(shell ppu-lv2-gcc -print-file-name'='crtend.o)
CRT_HEAD += $(shell ppu-lv2-gcc -print-file-name'='ecrtn.o)

PEXPORTPICKUP = ppu-lv2-prx-exportpickup

PPU_SRCS            = main.c
PPU_PRX_LDLIBS      = -lfs_stub -lrtc_stub -lnet_stub
PPU_PRX_TARGET      = gowithme_club.prx
PPU_PRX_STRIP_FLAGS = -s

# By default the gcc specs send linking to ps3ppuld, the SN Systems linker from
# ProDG, which is in no package of the offline SDK installer. The -mno-sn-ld
# flag switches to the GNU linker ppu-lv2-ld, which the toolchain does have.
#
# webMAN also adds --strip-unused-data here, but that is an SN linker option:
# the GNU linker does not know it and fails. We do without it, at the cost of a slightly larger size.
PPU_PRX_LDFLAGS    += -mno-sn-ld

PPU_CFLAGS += -Os -ffunction-sections -fdata-sections \
              -fno-builtin-printf -nodefaultlibs -std=gnu99 \
              -Wno-shadow -Wno-unused-parameter

# Only the .prx is built here. Signing is a separate step outside
# (scetool on the host, see the root Makefile, target sprx): make_fself gives
# a fake self, but the plugin must be signed with keys, as webMAN does.
all:
	$(MAKE) $(PPU_OBJS_DEPENDS)
	$(PPU_PRX_STRIP) --strip-debug --strip-section-header $(PPU_PRX_TARGET)

include $(CELL_MK_DIR)/sdk.target.mk
