include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# SoR3's search in a list of spans, and a line of Low WRAM (M4.2b).
SH_PROGRAM := saturn-spanbench
SH_SRCS := main.c sor3_data.c rows.c
SH_CFLAGS += -O2

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261231
# Match the order of the four area entries supplied by Yaul 1.0.0's IP template.
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN SPAN BENCH M4.2B
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
