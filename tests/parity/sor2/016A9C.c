/*
 * $016A9C sor2_signal_slide: Signal in A2 and the pass's D3.B,
 * from its state table (the pass reads nothing it leaves); work RAM is
 * compared.
 * Hits on a player request a $02xx sound, which takes the Z80 bus in
 * the driver: those captures do not replay (@unreplayable).
 *
 * @every 1
 * @unreplayable
 * @mutant s/random_below(0x14u) + 0x19u/random_below(0x14u) + 0x18u/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 3u/
 * @mutant s/OBJ_RISE) + step/OBJ_RISE) + step + 1u/
 * @mutant s/OBJ_MOVE_D6, 0x10u/OBJ_MOVE_D6, 0x11u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_slide(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x016A9Cu, call, "sor2_signal_slide", 2u)
