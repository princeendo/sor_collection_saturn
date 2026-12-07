/*
 * $01CBDA sor2_kind14_slow_down: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound requests are compared. The
 * stop (sound $0214) and the split ($01CD36, sound $0214) poll the Z80
 * bus in the driver; they replay like the rest, so the stop has
 * mutants. The split here needs a clamped area move, which no capture
 * makes; it has mutants in $01CCEE's spec.
 *
 * @every 1
 * @from 16090
 * @mutant s/- 0x00004000u;/- 0x00002000u;/
 * @mutant s/if ((v \& 0x80000000u) == 0u) return;/if ((v \& 0x80000000u) != 0u) return;/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 * @mutant s/sor2_w16(self + OBJ_COUNT_D0, 0x001Eu);/sor2_w16(self + OBJ_COUNT_D0, 0x001Fu);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x002Cu);/sor2_w16(self + OBJ_STATE, 0x002Eu);/
 * @mutant /^void sor2_kind14_slow_down/,/^}/s/sor2_sound_request(SOUND_SPLIT);/sor2_sound_request(0x0215u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_slow_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CBDAu, call, "sor2_kind14_slow_down", 2u)
