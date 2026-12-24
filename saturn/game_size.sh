#!/bin/sh
# Compile one game's lifted C for the SH-2 with the pinned Yaul SDK and print its size, before the game has a
# Saturn program to link. Compiled file by file (no link-time optimization), so the
# linked program can be smaller.
#
# Usage: saturn/game_size.sh sor1|sor2
set -eu
case ${1:-} in sor1) id=1 ;; sor2) id=2 ;; *) echo "Usage: $0 sor1|sor2" >&2; exit 2 ;; esac
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
docker run --rm --platform=linux/amd64 --network=none --env HOME=/tmp --env GAME="$1" --env ID="$id" \
    --mount "type=bind,source=$repo_dir/src,target=/src,readonly" "$sdk_image" /bin/sh -ec '
        mkdir /tmp/o && cd /tmp/o
        cat > Makefile <<"EOF"
SH_PROGRAM := size
include $(YAUL_INSTALL_ROOT)/share/pre.common.mk
SH_CFLAGS += -DSOR_GAME_ID=$(ID) -O2 -fno-lto -I/src/common -I/src/$(GAME)/game
SRCS := $(wildcard /src/$(GAME)/game/*.c)
objs: $(notdir $(SRCS:.c=.o))
%.o: /src/$(GAME)/game/%.c
	$(SH_CC) $(SH_CFLAGS) -specs=yaul.specs -specs=yaul-main.specs -c -o $@ $<
EOF
        make -s -j4 objs
        bin=$YAUL_INSTALL_ROOT/bin/sh2eb-elf
        if $bin-nm ./*.o | grep -E " _?(m68k_|md_vdp|md_bus|mdrt_)"; then echo "68000 runtime symbols" >&2; exit 1; fi
        $bin-size ./*.o | awk -v game="$GAME" "NR > 1 { t += \$1; d += \$2; b += \$3 }
            END { printf \"%s game code: %d files, text %d, data %d, bss %d bytes\n\", game, NR - 1, t, d, b }"
    '
