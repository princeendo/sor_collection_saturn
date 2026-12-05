/*
 * $02320E sor2_intro_picture_small: no register inputs; its caller reads
 * none. The intro runs before Stage 1 (route ticks 300 on), once a
 * showing. Every replay ends at the first frame wait, inside $00F6D0, so
 * a replay checks that the wait, with $001A18's frame work, comes first;
 * the map's unpacking and its port writes after it are checked by the
 * callees' specs ($0030C0, $022F10). The mutants: a bare VBlank wait
 * without the frame work, and the map unpacked before the wait.
 *
 * @from 300
 * @every 1
 * @join-every 1
 * @mutant s/    sor2_load_graphics(tiles, PICTURE_VRAM);/    sor2_wait_vblank();/
 * @mutant s/    sor2_load_graphics(tiles, PICTURE_VRAM);/    (void)sor2_decompress(map, MAP_BUFFER); sor2_load_graphics(tiles, PICTURE_VRAM);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_intro_picture_small();
    return true;
}

SOR2_PARITY_ENTRY(0x02320Eu, call, "sor2_intro_picture_small", 0u)
