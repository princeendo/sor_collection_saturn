include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

ifeq ($(DIAGNOSTIC),subsystems)
SH_PROGRAM := saturn-subsystems
SH_SRCS := subsystems.c
IP_TITLE := SATURN SUBSYSTEMS SYS-001
else ifeq ($(DIAGNOSTIC),wram)
SH_PROGRAM := saturn-wram
SH_SRCS := wram.c
IP_TITLE := SATURN WRAM TIMING
else ifeq ($(DIAGNOSTIC),pcm-stream)
SH_PROGRAM := saturn-pcm-stream
SH_SRCS := pcm_stream.c
IP_TITLE := SATURN SCSP PCM STREAM
else
SH_PROGRAM := saturn-diagnostic
SH_SRCS := main.c
IP_TITLE := SATURN DIAGNOSTIC SDK-001
endif
ifneq ($(filter wram pcm-stream,$(DIAGNOSTIC)),)
SH_CFLAGS += -O2
else
SH_CFLAGS += -Os
endif

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261123
# Match the order of the four area entries supplied by Yaul 1.0.0's IP template.
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
