include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Lifted-routine benchmark (M2.2b). build.sh copies the lifted SoR2 sources
# (src/sor2/game) and the common sources flat into the work directory and
# puts LIFT.BIN and CORE_US.PAK on the disc. No 68000 code.
SH_PROGRAM := saturn-liftbench
SH_SRCS := main.c sor_game_mem.c sat_hw.c sat_cd.c sat_pak.c sat_pak_table.c sat_spak.c sat_crc32.c $(sort $(wildcard sor2_*.c))
SH_CFLAGS += -O2 -I. $(EXTRA_CFLAGS)

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261204
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN LIFTBENCH M2.2B
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
