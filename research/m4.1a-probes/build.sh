#!/bin/sh
# Builds the probes' library into $OUT; run it from the repository root.
D=tools/host_ref/mdrt
clang -O2 -shared -fPIC -DMDRT_TRACE_HOOK -I$D research/m4.1a-probes/lab.c \
    $D/m68k.c $D/md_bus.c $D/md_vdp.c $D/md_render.c $D/md_dac.c -o "$OUT/lab.dylib"
