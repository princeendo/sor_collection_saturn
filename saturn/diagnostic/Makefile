include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

SH_PROGRAM := saturn-diagnostic
SH_SRCS := main.c
SH_CFLAGS += -Os

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261123
# Match the order of the four area entries supplied by Yaul 1.0.0's IP template.
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN DIAGNOSTIC SDK-001
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
