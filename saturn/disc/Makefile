# One collection executable per invocation (build_collection.sh runs it per
# target): TARGET=launcher, sor1, sor2 or sor3. Sources are copied into the
# work directory by the script (flat), as the diagnostic builds do.
include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

COMMON_SRCS := sat_crc32.c sat_hw.c sat_video.c sat_loading.c sat_pad.c sat_cd.c sat_pak.c sat_pak_table.c sat_spak.c sat_bup.c sat_save.c \
	sat_exec.c sat_heap.c exec_switch.sx
# Games: dual-mode audio (M0.3); ym_scsp.c is the Synthesized backend (§4.2).
GAME_SRCS := sat_audio.c ym_scsp.c sat_sound_provider.c
# The native games keep the launcher's loading screen up (sat_vdp_boot.c): Yaul's own
# vdp_init.o, which clears all VDP memory, under other names and without its LTO copy.
VDP_BOOT_OBJ := $(SH_BUILD_PATH)/yaul-vdp_init.o

ifeq ($(TARGET),launcher)
SH_PROGRAM := LAUNCHER
# The Sound Room (M1.3-sound): the games' audio, and SoR1's and SoR2's native sound
# drivers on their boundaries (sor?_sat_sound.c, sor?_sat_provider.c); no game logic.
# The stream's limits are the games' (below).
SH_SRCS := launcher_main.c shelf_model.c ui_shelf.c jukebox_model.c ui_jukebox.c \
	$(sort $(wildcard sor2_snd*.c)) sor2_data.c sor2_sat_sound.c sor2_sat_provider.c \
	sor1_snd.c sor1_data.c sor1_sat_sound.c sor1_sat_provider.c sor_game_mem.c \
	$(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSAT_AUDIO_FRAME_SECTOR_LIMIT=1u -DSAT_AUDIO_FRAME_FIFO_BYTES=2048u -DSOR2_DATA_TWO_HITS
IP_TITLE := SOR COLLECTION M0
else ifeq ($(TARGET),sor1)
SH_PROGRAM := SOR1
ifneq ($(SOR1_SLICE),0)
# The native game (M3.3-slice), the default (SOR1_SLICE=0: the M0 stub below): the lifted logic on sor1_sat_main.c, with SoR2's
# renderer and device answers. sor1_b09.c holds the pad read the scheduler holds back
# by --wrap, so it is compiled without LTO (SOR2_PAD_SRCS below says why).
NOLTO_OBJS := $(SH_BUILD_PATH)/nolto-sor1_b09.o
SH_SRCS := sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(filter-out sor1_b09.c,$(sort $(wildcard sor1_*.c))) \
	sor2_rnd.c sor2_draw.c sor2_vdp_port.c sor2_sat_io.c sor2_sat_pause.c $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=1 -DSOR1_SLICE -DSOR1_RENDER -DSOR2_SAT_IO_NO_BOUNDARY -DSAT_AUDIO_FX_FM_MASK=0xCu \
	-DSAT_VIDEO_WHILE_PLOTTING=sor1_sat_sound_work \
	-DSAT_AUDIO_FRAME_SECTOR_LIMIT=1u -DSAT_AUDIO_FRAME_FIFO_BYTES=2048u
SH_LDFLAGS += $(NOLTO_OBJS) $(VDP_BOOT_OBJ) -Wl,--wrap=sor1_pads_read
SH_SRCS += sat_vdp_boot.c
SH_CFLAGS += -DSAT_CD_NOTE_PLAY=sor1_sat_load_note_read # counts the starts of a disc read
else
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=1
endif
else ifeq ($(TARGET),sor2)
SH_PROGRAM := SOR2
# The lifted game logic (src/sor2/game, M2.2b), the VDP port decoder and
# renderer (src/sor2/render) and the Saturn platform layer (src/sor2/saturn).
SOR2_SRCS := $(sort $(wildcard sor2_*.c))
ifneq ($(SOR2_SLICE),0)
# The native game, the default (SOR2_SLICE=0: the M0 stub below): the
# lifted game on the platform layer (sor2_sat_main.c).
# FRAME_SECTOR_LIMIT 1: a stream moves at most 1 sector a frame (2 for a
# start's header and loop head, sat_audio.c);
# FRAME_FIFO_BYTES 2048: and writes at most 2 KiB into the FIFO.
#
# The VBlank handler's pad step runs at the start of the next frame, on that
# frame's pads (sor2_sat_main.c, rule 3): its two calls,
# sor2_read_pads_z80_off and sor2_pad_frame, go through the scheduler by
# --wrap. The link is LTO, which binds a call to a definition it holds
# without the linker's wrap (an IR call in the same partition is never an
# undefined reference), so the two files that define them are compiled
# without LTO and linked as plain objects: every call to them from the
# game's IR is then an undefined reference, which --wrap redirects.
SOR2_PAD_SRCS := sor2_pads.c sor2_io_pads.c
NOLTO_OBJS := $(addprefix $(SH_BUILD_PATH)/nolto-,$(SOR2_PAD_SRCS:.c=.o))
SH_SRCS := sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(filter-out $(SOR2_PAD_SRCS),$(SOR2_SRCS)) \
	$(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=2 -DSAT_AUDIO_FRAME_SECTOR_LIMIT=1u -DSAT_AUDIO_FRAME_FIFO_BYTES=2048u
SH_LDFLAGS += $(NOLTO_OBJS) $(VDP_BOOT_OBJ) -Wl,--wrap=sor2_read_pads_z80_off -Wl,--wrap=sor2_pad_frame
SH_SRCS += sat_vdp_boot.c
else
# The M0 stub game (the M0.2/M0.3/M2.1b gates' SOR2.BIN); the lifted code
# is linked but unreached.
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx \
	$(filter-out sor2_sat_%.c sor2_residency.c,$(SOR2_SRCS)) $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=2
endif
else ifeq ($(TARGET),sor3)
SH_PROGRAM := SOR3
SH_SRCS := stub_game_main.c sor_game_mem.c sor_fiber.c sor_fiber_sh2.sx $(GAME_SRCS) $(COMMON_SRCS)
SH_CFLAGS += -DSOR_GAME_ID=3
SH_LDFLAGS += -Wl,--defsym=__exec_max=847872 # before footprint.x, as __route_allow
ifneq ($(SOR3_GAME),)
# The lifted routines and their data lookup, linked but not run (tools/saturn/sor3_size.sh,
# M4.2), until M4.3 has a platform layer. sor3_roots.c keeps them all in.
SH_SRCS += $(sort $(wildcard sor3_*.c))
SH_CFLAGS += -DSOR3_LATE_READS
SH_LDFLAGS += -Wl,--undefined=_sor3_roots
endif
else
$(error TARGET is launcher, sor1, sor2 or sor3)
endif
IP_TITLE ?= SOR COLLECTION M0

SH_CFLAGS += -O2 -I. $(EXTRA_CFLAGS)
# before footprint.x: DEFINED sees only symbols defined ahead of the script
ifneq ($(findstring _ROUTE,$(EXTRA_CFLAGS)),)
SH_LDFLAGS += -Wl,--defsym=__route_allow=0x8000
endif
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
# 0x06001E00 as every console-proven image (saturn/*/Makefile); the slave stays off.
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk

ifneq ($(NOLTO_OBJS),)
# The pad-step files without LTO (see SOR2_PAD_SRCS above).
$(SH_BUILD_PATH)/nolto-%.o: %.c
	@mkdir -p $(dir $@)
	$(SH_CC) $(SH_CFLAGS) $(foreach specs,$(SH_SPECS),-specs=$(specs)) -fno-lto -c -o $@ $<

$(VDP_BOOT_OBJ):
	@mkdir -p $(dir $@)
	cd $(dir $@) && $(SH_AR) x $(YAUL_INSTALL_ROOT)/$(YAUL_ARCH_SH_PREFIX)/lib/libyaul.a vdp_init.o
	$(SH_OBJCOPY) -R '.gnu.lto_*' -R '.gnu.debuglto_*' --redefine-sym ___vdp_init=_vdp_init_yaul \
		--redefine-sym _cpu_dmac_memset=_vdp_init_clear $(dir $@)vdp_init.o $@
	rm $(dir $@)vdp_init.o

$(SH_BUILD_PATH)/$(SH_PROGRAM).elf: $(NOLTO_OBJS) $(VDP_BOOT_OBJ)
endif
