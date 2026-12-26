include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Renderer bench (M2.2b). build.sh copies the renderer (src/sor2/render),
# sat_video and sat_pak flat into the work directory and the recorded
# frames (C<k>A.BIN, C<k>B.BIN) onto the disc. No 68000 code.
SH_PROGRAM := saturn-rendbench
SH_SRCS := main.c sat_video.c sat_hw.c sat_cd.c sat_pak.c sat_pak_table.c sor2_vdp_port.c sor2_draw.c sor2_rnd.c
SH_CFLAGS += -O2 -I. $(EXTRA_CFLAGS)

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261204
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN RENDBENCH M2.2B
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
