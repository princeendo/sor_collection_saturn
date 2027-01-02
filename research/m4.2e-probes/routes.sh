#!/bin/sh
# Usage, in the repository's folder: research/m4.2e-probes/routes.sh PACKS WORK [ROUTE ...]
# Each of the 22 recorded games, or those named, one after the other (some minutes each).
set -eu
packs=$1 work=$2
shift 2
core=tools/host_ref/mdrt
warn="-std=c11 -O2 -Wall -Wextra -Werror"
# Two steps: the two sides have headers of their own.
clang $warn -Isrc/sor3/game -Isrc/common -DSOR3_LATE_READS -c research/m4.2e-probes/tables_c.c -o "$work/side.o"
for f in src/sor3/game/sor3_sys_b001.c src/sor3/game/sor3_data.c src/sor3/game/sor3_late.c src/sor3/game/sor3_packs.c \
    src/common/sat_spak.c src/common/sat_crc32.c; do
    clang $warn -Isrc/sor3/game -Isrc/common -DSOR3_LATE_READS -c "$f" -o "$work/$(basename "$f" .c).o"
done
clang $warn -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -I$core research/m4.2e-probes/routes.c $core/m68k.c $core/md_bus.c \
    $core/md_vdp.c $core/md_render.c $core/md_dac.c "$work/side.o" "$work"/sor3_*.o "$work"/sat_*.o -o "$work/routes"
[ $# -gt 0 ] || set -- $(ls research/m4.1c-routes/*.txt | sed 's|.*/||; s|\.txt$||')
for r in "$@"; do
    unset TABLES_JAPAN
    case $r in
        us*) rom=streets-of-rage-3-usa.md all=US_ALL.PAK ;;
        jp*) rom=bare-knuckle-3-japan.md all=JP_ALL.PAK; export TABLES_JAPAN=1 ;;
        eu*) rom=streets-of-rage-3-europe.md all=EU_ALL.PAK ;;
    esac
    # The last of the options is the console.
    options=$(sed -n 's/^# options: //p' "research/m4.1c-routes/$r.txt")
    region=${options##* }
    options="${options% *} --lag-free"
    rm -rf "$work/$r"
    TABLES_ALL=$packs/SOR3/$all "$work/routes" --no-ppm --timing exact --script "research/m4.1c-routes/$r.txt" \
        $options "$region" "local/inputs/$rom" "$work/$r" > "$work/$r.log" 2>&1 || { tail -3 "$work/$r.log"; exit 1; }
    echo "$r: $(grep '^tables' "$work/$r.log"); $(grep -o 'vdp=[0-9A-F]*.*faulted=[0-9]' "$work/$r.log" | tail -1)"
    rm -rf "$work/$r"
done
