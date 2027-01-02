#!/bin/sh
# Usage, in the repository's folder: research/m4.2e-probes/tables.sh PACKS WORK
# PACKS is pack_sor3.py's OUT_DIR, WORK a folder for the two programs.
set -eu
for late in "" -DSOR3_LATE_READS; do
    clang -std=c11 -O1 -g -fsanitize=address,undefined -Wall -Wextra -Werror $late -DSOR3_PACKS_MAX=400u \
        -Itools/host_ref/mdrt -Isrc/sor3/game -Isrc/common research/m4.2e-probes/tables.c tools/host_ref/mdrt/m68k.c \
        src/sor3/game/sor3_sys_b001.c src/sor3/game/sor3_data.c src/sor3/game/sor3_late.c src/sor3/game/sor3_packs.c \
        src/common/sat_spak.c src/common/sat_crc32.c -o "$2/tables$late"
    for e in "US 1452 1464 1776" "JP 2424 2436 2748" "EU 1452 1464 1776"; do
        set -- "$1" "$2" $e
        echo "$3 ${late:-packs}: $("$2/tables$late" "$1/SOR3/$3.PAK" "$1/SOR3/$3_ALL.PAK" "$4" "$5" "$6")"
    done
done
