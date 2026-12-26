#!/bin/sh
# Builds used.c against run_mdrt of the branch m41-ref (or REF), taken from git, into
# $OUT (any directory outside the repository). Run it from the repository root.
set -eu
: "${OUT:?a directory for the program and the runs}"
mkdir -p "$OUT"
git archive "${REF:-m41-ref}" tools/host_ref/mdrt | tar -x -C "$OUT"
D=$OUT/tools/host_ref/mdrt
set -- "$D/m68k.c" "$D/md_bus.c" "$D/md_vdp.c" "$D/md_render.c" "$D/md_dac.c"
clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -I"$D" \
    research/m4.1b-probes/used.c "$@" -o "$OUT/used"
