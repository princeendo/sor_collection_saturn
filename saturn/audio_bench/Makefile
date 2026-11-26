include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Audio cost benchmark (EXP-0028): ymfm YM2612 + SN76489 on the master SH-2.
SH_PROGRAM := saturn-audio-bench
SH_SRCS := main.cpp audio_core.cpp ymfm_opn.cpp ymfm_adpcm.cpp ymfm_ssg.cpp sn76489.c
SH_CFLAGS += -O2 -I.
SH_CXXFLAGS += -std=c++14 -fno-exceptions -fno-rtti -isystem compat

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261125
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SOR1 AUDIO COST BENCHMARK
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
