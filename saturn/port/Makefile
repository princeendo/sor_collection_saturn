include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

SH_PROGRAM := saturn-sor1
SH_SRCS := main.c saturn_video.c aot_gen.c m68k.c md_vdp.c md_bus.c
BUILTIN_ASSETS := rom.bin;rom_payload
SH_CFLAGS += -O2

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261125
IP_TITLE := STREETS OF RAGE SATURN PORT-001
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
