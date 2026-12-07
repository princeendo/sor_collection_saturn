/*
 * $01EC54 sor2_kind48_land: enemy kind $30 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared. The
 * animation's end (sound $010E, whose driver path reads the Z80 bus)
 * replays now that every device read is answered; a sweep sets +$1E
 * bit 0, and the end path has mutants.
 *
 * @every 1
 * @from 124600
 * @sweep FFFC22 0 0 --or8 1E 01 --max 16
 * @mutant s/OBJ_FRAME_END) \& 1u) != 0u/OBJ_FRAME_END) \& 1u) == 0u/
 * @mutant s/| 0x10u));/| 0x20u));/
 * @mutant s/SOUND_KIND48 = 0x010Eu/SOUND_KIND48 = 0x010Fu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x1Cu);/sor2_w16(self + OBJ_STATE, 0x1Eu);/
 * @mutant s/| 0x32u));/| 0x30u));/
 * @mutant s/OBJ_MOVE) + 1u));/OBJ_MOVE) + 2u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_land(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EC54u, call, "sor2_kind48_land", 2u)
