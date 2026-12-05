/*
 * $02325E sor2_intro_load: no register inputs; its caller reads none.
 * The intro runs before Stage 1 (route ticks 300 on), once a showing.
 * Every replay ends at the first frame wait, inside $00F6D0, so a replay
 * checks that the wait, with $001A18's frame work, comes first; the
 * palette and the objects are set after the later waits and are not
 * checked by replay. The mutants: a bare VBlank wait without the frame
 * work, and the palette set before the wait.
 *
 * @from 300
 * @every 1
 * @join-every 1
 * @mutant s/    sor2_load_graphics(INTRO_TILES_A, INTRO_TILES_A_CMD);/    sor2_wait_vblank();/
 * @mutant s/    sor2_load_graphics(INTRO_TILES_A, INTRO_TILES_A_CMD);/    sor2_w16(PALETTE_BUFFER, 0x0EEEu); sor2_load_graphics(INTRO_TILES_A, INTRO_TILES_A_CMD);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_intro_load();
    return true;
}

SOR2_PARITY_ENTRY(0x02325Eu, call, "sor2_intro_load", 0u)
