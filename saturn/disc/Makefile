# One collection executable per invocation (build_collection.sh runs it per
# target): TARGET=launcher, sor1, sor2 or sor3. Sources are copied into the
# work directory by the script (flat), as the diagnostic builds do.
include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

COMMON_SRCS := sat_crc32.c sat_hw.c sat_video.c sat_pad.c sat_pak.c sat_spak.c sat_bup.c \
	sat_exec.c sat_heap.c exec_switch.sx
# Games: dual-mode audio (M0.3); ym_scsp.c is the Synthesized backend (§4.2).
GAME_SRCS := sat_audio.c ym_scsp.c

ifeq ($(TARGET),launcher)
SH_PROGRAM := LAUNCHER
SH_SRCS := launcher_main.c $(COMMON_SRCS)
IP_TITLE := SOR COLLECTION M0
else ifeq ($(TARGET),sor1)
SH_PROGRAM := SOR1
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=1
else ifeq ($(TARGET),sor2)
SH_PROGRAM := SOR2
# The lifted game logic (src/sor2/game, M2.2b), the VDP port decoder and
# renderer (src/sor2/render) and the Saturn platform layer (src/sor2/saturn).
SOR2_SRCS := $(sort $(wildcard sor2_*.c))
ifeq ($(SOR2_SLICE),1)
# The M2.2b slice: the lifted game on the platform layer (sor2_sat_main.c).
# FRAME_SECTOR_LIMIT 2: a stream restart moves at most 2 sectors a frame.
SH_SRCS := sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(SOR2_SRCS) $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=2 -DSAT_AUDIO_FRAME_SECTOR_LIMIT=2u
else
# The M0 stub game (the M0.2/M0.3/M2.1b gates' SOR2.BIN); the lifted code
# is linked but unreached.
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx \
	$(filter-out sor2_sat_%.c,$(SOR2_SRCS)) $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=2
endif
else ifeq ($(TARGET),sor3)
SH_PROGRAM := SOR3
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=3
else
$(error TARGET is launcher, sor1, sor2 or sor3)
endif
IP_TITLE ?= SOR COLLECTION M0

SH_CFLAGS += -O2 -I. $(EXTRA_CFLAGS)
SH_LDFLAGS += -Wl,-T,footprint.x

# LINK_LAYOUT=sor (default): sor.x, yaul.x with .uncached before .bss (see
# its header). LINK_LAYOUT=yaul: the pinned yaul.x unchanged, kept to
# reproduce why (M0.2).
LINK_LAYOUT ?= sor
ifeq ($(LINK_LAYOUT),sor)
SH_SPECS := $(CURDIR)/sor.specs yaul-main.specs
endif

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261203
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06002000
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
