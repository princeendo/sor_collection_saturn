/*
 * $011564 sor1_panel_palette: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFF480 01 --set8 FFF481 23
 * @mutant s/0x0115ACu/0x0115AEu/
 * @mutant s/sor1_tiles_unpack(5u)/sor1_tiles_unpack(4u)/
 * @mutant s/0x5B200003u/0x5B200002u/
 * @mutant s/0x01158Cu/0x01158Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_panel_palette();
    return true;
}

SOR1_PARITY_ENTRY(0x011564u, call, "sor1_panel_palette", 0u)
