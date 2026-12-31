#!/bin/sh
# Compile SoR3's lifted routines for the Saturn as saturn/disc/ does, with the stub's main
# program, and print the bytes a 68000 instruction (research/m4.1e-probes/owners.py; M4.2).
# Nothing runs them yet: this shows that they compile without a warning, and their size.
#
# Usage: tools/saturn/sor3_size.sh [LABEL]     (needs Docker and the USA's cartridge)
set -eu
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$repo_dir/build"
out=$(mktemp -d "$repo_dir/build/${1:-sor3-size}.XXXXXX")
image=$(sed -n 's/^sdk_image=//p' "$repo_dir/saturn/disc/build_collection.sh")
mkdir -p "$out/src" "$out/cd"
cd "$repo_dir"
cp src/common/*.c src/common/*.h src/common/*.inc src/audio/ym_scsp.c src/audio/ym_scsp.h \
    src/audio/scsp_seq68k.inc src/sor3/game/*.c src/sor3/game/*.h \
    saturn/disc/Makefile saturn/disc/footprint.x saturn/disc/sor.x "$out/src"
rm "$out/src/sor_fiber_host.c"
cp src/common/exec_switch.S "$out/src/exec_switch.sx"
cp src/common/sor_fiber.S "$out/src/sor_fiber_sh2.sx"
cp src/stub_game/main.c "$out/src/stub_game_main.c"
printf '#define SAT_AUDIO_TRACK "AUDIO/S3_00.ADP"\n' > "$out/src/sat_audio_track.h"
# Every routine that a batch's header declares and that no lifted C calls yet (one that has a
# caller is kept by it, or is part of it), and a platform that does nothing.
{
    echo '#include "sor3_packs.h"'
    for h in src/sor3/game/sor3_b[0-9]*.h; do echo "#include \"${h##*/}\""; done
    cat << 'C'
void sor3_dev_write(uint32_t a, uint32_t v, uint8_t s) { *(volatile uint32_t *)a = v + s; }
uint32_t sor3_dev_read(uint32_t a, uint8_t s) { return *(volatile uint32_t *)a + s; }
void sor3_dev_tiles(const uint8_t *p, uint32_t n) { *(const uint8_t *volatile *)n = p; }
void sor3_dev_cells(const uint8_t *p, uint32_t n) { *(const uint8_t *volatile *)n = p; }
void sor3_sound_start(void) { sor3_dev_write(0u, 0u, 0u); }
void sor3_sound_tick(void) { sor3_dev_write(0u, 0u, 1u); }
uint32_t sor3_sound_request(uint32_t r) { return sor3_dev_read(r, 1u); }
void sor3_late_read(uint32_t sector, uint8_t *to) { *(uint8_t *volatile *)sector = to; }
_Noreturn void sor3_stop(sor3_stop_t w, uint32_t a, uint32_t v) {
    for (;;) sor3_dev_write(a, v, (uint8_t)w);
}
uint8_t sor3_edition;
extern const void *const sor3_roots[];
const void *const sor3_roots[] = {
    (const void *)sor3_pack_open, (const void *)sor3_pack_close, (const void *)sor3_packs_ready,
C
    sed -n 's/^[a-z][a-z0-9_ ]*[ *]\(sor3_[a-z0-9_]*\)(.*/\1/p' src/sor3/game/sor3_b[0-9]*.h |
        while read -r name; do
            uses=$(cat src/sor3/game/*.c | grep -ow "$name" | wc -l)
            [ "$uses" -gt 1 ] || echo "    (const void *)$name,"
        done
    echo '};'
} > "$out/src/sor3_roots.c"
docker run --rm --platform=linux/amd64 --network=none --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$out,target=/work" --env HOME=/tmp --env YAUL_CDB=0 \
    "$image" /bin/sh -ec '
        cd /work/src
        sed "s|-T ldscripts/yaul.x|-T /work/src/sor.x|" \
            "$(find "$YAUL_INSTALL_ROOT" -name yaul.specs | head -n 1)" > sor.specs
        make --no-print-directory NOCOLOR=1 TARGET=sor3 SOR3_GAME=1 SH_BUILD_DIR=/work/obj/sor3 \
            LINK_LAYOUT=sor EXTRA_CFLAGS="-Wall -Wextra -Werror" /work/obj/sor3/SOR3.bin
        cp /work/obj/sor3/SOR3.bin /work/cd/SOR3.BIN
        if grep -E " _?(m68k_|md_vdp|md_bus|md_render|mdrt_|aot_)" /work/obj/sor3/SOR3.sym; then exit 1; fi
    ' > "$out/log" 2>&1 || { tail -40 "$out/log" >&2; exit 1; }
./invenv.sh python research/m4.1e-probes/owners.py "$out" sor3
./invenv.sh python -m tools.saturn.sor3_size "$out"
echo "$out"
