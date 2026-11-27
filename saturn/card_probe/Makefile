include $(YAUL_INSTALL_ROOT)/share/pre.common.mk

# Satiator card probe (EXP-0035, Task 12b). No cartridge input. build.sh
# copies saturn/card/ to card/ and saturn/vendor/libsatiator/ to
# vendor/libsatiator/, the layout card_write.c's include expects.
SH_PROGRAM := saturn-card-probe
SH_SRCS := main.c card/card_write.c card/card_text.c card/satiator_os.c
SH_CFLAGS += -O2
ifneq ($(PROBE_BUILD_ID),)
SH_CFLAGS += -DPROBE_BUILD_ID='"$(PROBE_BUILD_ID)"'
endif

IP_VERSION := V1.000
IP_RELEASE_DATE := 20261126
# Match the order of the four area entries supplied by Yaul 1.0.0's IP template.
IP_AREAS := JTUE
IP_PERIPHERALS := J
IP_TITLE := SATURN CARD PROBE EXP-0035
IP_MASTER_STACK_ADDR := 0x06004000
IP_SLAVE_STACK_ADDR := 0x06001E00
IP_1ST_READ_ADDR := 0x06004000

include $(YAUL_INSTALL_ROOT)/share/post.common.mk
