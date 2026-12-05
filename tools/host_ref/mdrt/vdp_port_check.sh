#!/bin/sh
# Host check of SoR2's VDP port decoder (src/sor2/render/sor2_vdp_port.c).
#
# Builds run_mdrt with -DMDRT_PORT_CHECK: every VDP port write the reference
# 68000 makes also goes to the decoder, whose events build a shadow of VRAM,
# CRAM, VSRAM and the registers, compared with md_vdp's at the end of every
# frame (with the decoder's address, code and pending state). Runs, lag-free
# and with exact timing:
#   - research/m2.2a-routes/2p-ab-brawl.txt (life held) from boot to the end
#     of Stage 1, tick 15,490;
#   - tests/parity/scripts/sor2_p2_join.txt, whole;
#   - both again with PORT_CHECK_RUNS=1: the decoder as the Saturn slice
#     drives it (runs on, data port words through sor2_vdp_port_data).
# Expected: no differing byte on any frame.
#
# Failure case: each deliberate decoder error (SOR2_VDP_PORT_MUTANT 1-6,
# listed in sor2_vdp_port.c) must be detected by the two runs (reported
# with the port state compared, and by memory alone, PORT_CHECK_MEMORY_ONLY)
# or by the synthetic unit test, tests/c/test_sor2_vdp_port.c, which also
# runs unmutated first. The routes never use a DMA length of 0, a source
# crossing its 128 KiB window or a data word to an odd VRAM address; the
# unit test covers those, and stretches of data words
# (sor2_vdp_port_data_words, which the runs here do not call).
#
# Usage: tools/host_ref/mdrt/vdp_port_check.sh OUT_DIR
#   ROM  default local/inputs/streets-of-rage-2-usa.md
# Writes only under OUT_DIR. Exit status 0 only when the decoder passes and
# every mutant is detected.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
cd "$repo_dir"

want=4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1
have=$(shasum -a 256 "$rom" | cut -d ' ' -f 1)
if [ "$have" != "$want" ]; then
    printf '%s: SHA-256 %s, expected %s (SoR2 USA)\n' "$rom" "$have" "$want" >&2
    exit 1
fi

m=tools/host_ref/mdrt
build() { # OUT [extra flags]
    o=$1
    shift
    clang -std=c11 -Wall -Wextra -Werror -O2 -I$m -DMDRT_PORT_CHECK "$@" \
        $m/run_mdrt.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
        src/sor2/render/sor2_vdp_port.c -o "$o"
}
run() { # EXE NAME [MEMORY_ONLY] -> prints the port-check line; status of the run
    rm -rf "$out/run"
    memory_only=${3:-0}
    case $2 in
        route) set -- "$1" --port-check 15490 --hold-life --script research/m2.2a-routes/2p-ab-brawl.txt ;;
        join) set -- "$1" --port-check 0 --script tests/parity/scripts/sor2_p2_join.txt ;;
    esac
    exe=$1
    shift
    status=0
    PORT_CHECK_MEMORY_ONLY=$memory_only "$exe" "$@" --no-ppm --lag-free --timing exact ntsc-u "$rom" "$out/run" > "$out/run.out" 2> "$out/run.err" ||
        status=$?
    rm -rf "$out/run"
    grep '^port-check' "$out/run.out" || true
    head -n 1 "$out/run.err"
    return $status
}

unit() { # EXE -> status of the unit test
    "$1" > "$out/unit.out" 2>&1 || { head -n 1 "$out/unit.out"; return 1; }
    tail -n 1 "$out/unit.out"
}
build_unit() { # OUT [extra flags]
    o=$1
    shift
    clang -std=c11 -Wall -Wextra -Werror -O2 -I$m "$@" tests/c/test_sor2_vdp_port.c \
        src/sor2/render/sor2_vdp_port.c $m/md_vdp.c -o "$o"
}

fail=0
build "$out/run_mdrt_port"
build_unit "$out/unit"
for r in route join; do
    printf 'decoder %s: ' "$r"
    if ! run "$out/run_mdrt_port" "$r"; then
        fail=1
    fi
done
export PORT_CHECK_RUNS=1
for r in route join; do
    printf 'decoder %s, runs and the data port path (PORT_CHECK_RUNS=1): ' "$r"
    if ! run "$out/run_mdrt_port" "$r"; then
        fail=1
    fi
done
unset PORT_CHECK_RUNS
printf 'decoder unit: '
unit "$out/unit" || fail=1
for n in 1 2 3 4 5 6; do
    build "$out/run_mdrt_mutant$n" -DSOR2_VDP_PORT_MUTANT=$n
    build_unit "$out/unit_mutant$n" -DSOR2_VDP_PORT_MUTANT=$n
    by=''
    for r in route join; do
        printf 'mutant %s %s: ' "$n" "$r"
        run "$out/run_mdrt_mutant$n" "$r" || by="$by $r"
        printf 'mutant %s %s, memory only: ' "$n" "$r"
        run "$out/run_mdrt_mutant$n" "$r" 1 || by="$by $r(memory)"
    done
    printf 'mutant %s unit: ' "$n"
    unit "$out/unit_mutant$n" || by="$by unit"
    if [ -n "$by" ]; then
        printf 'mutant %s: detected by%s\n' "$n" "$by"
    else
        printf 'mutant %s: NOT detected\n' "$n"
        fail=1
    fi
done
rm -f "$out"/run_mdrt_* "$out"/unit* "$out/run.out" "$out/run.err"
exit $fail
