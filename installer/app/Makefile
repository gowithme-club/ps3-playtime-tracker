# Установщик: программа на Cell SDK. Собирается в той же виртуалке, что и
# плагин (корневой Makefile, цель sprx); запускает сборку и упаковку
# installer/build.sh.

CELL_MK_DIR = $(CELL_SDK)/samples/mk
include $(CELL_MK_DIR)/sdk.makedef.mk

BUILD_TYPE = release

TITLE_ID ?= GOWITHME0

PPU_SRCS     = main.c canvas.c screens.c files.c loader.c net.c ../third_party/qrcodegen.c
PPU_TARGET   = installer.elf
PPU_INCDIRS += -I. -I../third_party -I../../plugin
PPU_LDLIBS   = -lgcm_cmd -lgcm_sys_stub -lsysutil_stub -lsysmodule_stub \
               -lfs_stub -lio_stub -lnet_stub -lnetctl_stub -lm
# Как у плагина: линкер SN в установщике SDK отсутствует, берём GNU.
PPU_LDFLAGS += -mno-sn-ld
PPU_CFLAGS  += -O2 -std=gnu99 -Wall -Wno-unused-function -DTITLE_ID=\"$(TITLE_ID)\"

include $(CELL_MK_DIR)/sdk.target.mk
