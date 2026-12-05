/*
 * $015950 sor2_electra_enter: Electra in A2, from her state
 * table (the pass reads nothing it leaves); work RAM and the sound
 * request are compared.
 * Its jump-in path's sound request $0208 takes the Z80 bus in the
 * driver, which no replay answers: those captures are skipped
 * (@unreplayable).
 * The test of a player within $40 across ($0162F8) has no mutant: at
 * the boundary the original jumps in, and that sound does not replay.
 *
 * @every 1
 * @unreplayable
 * @mutant s/if (level > 6u) level = 6u;/if (level > 5u) level = 5u;/
 * @mutant s/level << 5/level << 4/
 * @mutant s/OBJ_STATE, 0x16u/OBJ_STATE, 0x14u/
 * @mutant s/0xFF000000u)/0xFE000000u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_enter(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015950u, call, "sor2_electra_enter", 2u)
