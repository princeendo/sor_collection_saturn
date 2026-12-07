/*
 * $01CBDA sor2_kind14_slow_down: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound requests are compared. The
 * stop (sound $0214) and the split ($01CD36, sound $0214) take the Z80
 * bus, so no replay finishes them: those paths are unchecked here
 * ($01CD36's split is checked through $01D050's spec).
 *
 * @every 1
 * @unreplayable
 * @from 16090
 * @mutant s/- 0x00004000u;/- 0x00002000u;/
 * @mutant s/if ((v \& 0x80000000u) == 0u) return;/if ((v \& 0x80000000u) != 0u) return;/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_slow_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CBDAu, call, "sor2_kind14_slow_down", 2u)
