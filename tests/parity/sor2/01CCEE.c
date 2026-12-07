/*
 * $01CCEE sor2_kind14_cross: the enemy in A2, the dispatcher's D3.B. The
 * dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. The split ($01CD36) plays sound $0214, which
 * takes the Z80 bus: no replay finishes it, so only the frames before
 * it (attack, move) and the range's outer edges are checked here; the
 * split itself is checked through $01D050's spec.
 *
 * @every 1
 * @unreplayable
 * @from 18950
 * @mutant s/x >= 0x0050 \&\& x <= 0x00F0/x >= 0x0030 \&\& x <= 0x00F0/
 * @mutant s/x >= 0x0050 \&\& x <= 0x00F0/x >= 0x0050 \&\& x <= 0x0110/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 * @mutant s/    sor2_twin_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_cross(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CCEEu, call, "sor2_kind14_cross", 2u)
