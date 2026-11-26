include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

ifeq ($(PROFILE_WRAM),1)
SH_PROGRAM := saturn-wram-frame
SH_SRCS := frame_timing.c
BUILTIN_ASSETS := rom.bin;rom_payload
IP_TITLE := SATURN WRAM FRAME TIMING
else ifeq ($(PORT_BENCH),1)
SH_PROGRAM := saturn-sor1-bench
SH_SRCS := main.c
SH_CFLAGS += -DPORT_BENCH
IP_TITLE := STREETS OF RAGE ROUTE BENCHMARK
else
SH_PROGRAM := saturn-sor1
SH_SRCS := main.c
IP_TITLE := STREETS OF RAGE SATURN PORT-001
endif
SH_SRCS += saturn_video.c saturn_sound.c ym_scsp.c aot_gen.c m68k.c md_vdp.c md_bus.c md_dac.c
SH_CFLAGS += -O2
ifeq ($(MDRT_PROFILE),1)
SH_CFLAGS += -DMDRT_PROFILE
endif
ifeq ($(BENCH_COMBAT),1)
SH_CFLAGS += -DBENCH_COMBAT
endif
ifeq ($(BENCH_DUMP),1)
SH_CFLAGS += -DBENCH_DUMP
endif
ifeq ($(BENCH_PACED),1)
SH_CFLAGS += -DBENCH_PACED
endif
ifeq ($(BENCH_CHECK),1)
SH_CFLAGS += -DBENCH_CHECK
endif
ifeq ($(BENCH_VERIFY),1)
SH_CFLAGS += -DBENCH_VERIFY
endif
ifneq ($(SOUND),)
SH_CFLAGS += -DPORT_SOUND=$(SOUND)
endif
ifneq ($(PACING),)
SH_CFLAGS += -DPORT_PACING=$(PACING)
endif
ifeq ($(VIDEO_FULL_SYNC),1)
SH_CFLAGS += -DSATURN_VIDEO_FULL_SYNC
endif
# 68000 timing mode (m68k_timing_t) the translated code was generated for
# (build.sh TIMING, EXP-0035).
ifneq ($(MDRT_TIMING),)
SH_CFLAGS += -DMDRT_TIMING=$(MDRT_TIMING)
endif
ifeq ($(PORT_SSHOFF),1)
SH_CFLAGS += -DPORT_SSHOFF
endif

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261125
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
