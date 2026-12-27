#!/bin/sh
# Builds into $OUT what the probes of M4.1c use: run (run_mdrt), lab.dylib (the bot) and
# stages (used.c of M4.1b, recording stages). Run it from the repository root.
set -eu
: "${OUT:?a directory for the programs and the runs}"
mkdir -p "$OUT"
D=tools/host_ref/mdrt
set -- "$D/m68k.c" "$D/md_bus.c" "$D/md_vdp.c" "$D/md_render.c" "$D/md_dac.c"
clang -std=c11 -O2 -DMDRT_TRACE_HOOK -I"$D" "$D/run_mdrt.c" "$@" -o "$OUT/run"
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN \
    -DUSED_STAGES -I"$D" research/m4.1b-probes/used.c "$@" -o "$OUT/stages"
sh research/m4.1a-probes/build.sh
