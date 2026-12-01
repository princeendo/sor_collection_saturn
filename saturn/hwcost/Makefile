include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Hardware cost microbenchmarks (EXP-0035). No cartridge input.
SH_PROGRAM := saturn-hwcost
SH_SRCS := main.c rows.c
SH_CFLAGS += -O2
# EXP-0073: every row with the slave idle, parked in SLEEP, and stopped.
ifeq ($(HWCOST_SLAVE_MODES),1)
SH_CFLAGS += -DHWCOST_SLAVE_MODES
endif
# EXP-0082: HW-DUAL, the slave idle, working and stopped, from dual.c.
ifeq ($(HWCOST_SLAVE_MODES),2)
SH_SRCS := dual.c rows.c
endif
# EXP-0084: HW-BSC, the slave's bus state controller and standby, from bsc.c.
ifeq ($(HWCOST_SLAVE_MODES),3)
SH_SRCS := bsc.c rows.c
endif

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261126
# Match the order of the four area entries supplied by Yaul 1.0.0's IP template.
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN HW COST EXP-0035
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
