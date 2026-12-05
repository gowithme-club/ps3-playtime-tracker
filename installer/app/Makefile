# Installer: a program on the Cell SDK. Built in the same VM as the
# plugin (root Makefile, target sprx); the build and packaging are run by
# installer/build.sh.

CELL_MK_DIR = $(CELL_SDK)/samples/mk
include $(CELL_MK_DIR)/sdk.makedef.mk

BUILD_TYPE = release

TITLE_ID ?= GOWITHME0

PPU_SRCS     = main.c canvas.c screens.c files.c loader.c net.c ../third_party/qrcodegen.c
PPU_TARGET   = installer.elf
PPU_INCDIRS += -I. -I../third_party -I../../plugin
PPU_LDLIBS   = -lgcm_cmd -lgcm_sys_stub -lsysutil_stub -lsysutil_userinfo_stub -lsysmodule_stub \
               -lfs_stub -lio_stub -lnet_stub -lnetctl_stub -lm
# As for the plugin: the SN linker is absent from the installer SDK, so we use GNU.
PPU_LDFLAGS += -mno-sn-ld
PPU_CFLAGS  += -O2 -std=gnu99 -Wall -Wno-unused-function -DTITLE_ID=\"$(TITLE_ID)\"

include $(CELL_MK_DIR)/sdk.target.mk
