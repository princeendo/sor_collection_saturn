include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Native routine benchmark (EXP-0044). build.sh supplies aot_gen.c,
# test_points.c, the native sources under native/ and the lean_*/chk_*
# wrappers, and puts CALLS.BIN on the disc.
NATIVE_FILES := 020d0e 020df4 021dd8 021e98 021f6a natives
SH_PROGRAM := saturn-natbench
SH_SRCS := main.c m68k.c aot_gen.c test_points.c \
	$(foreach f,$(NATIVE_FILES),native/sor2/sor2_$(f).c lean_$(f).c chk_$(f).c)
SH_CFLAGS += -O2 -I. -Inative -DMDRT_TIMING=2

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261126
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN NATIVE BENCH EXP-0044
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
