/*
 * $01BFD6 sor2_kind22_crouch: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM is compared.
 *
 * The sweeps: the count +$D4 at its end (1) and run on; hit and held.
 *
 * @every 1
 * @from 73000
 * @sweep FFFC22 0 0 --set8 D4 00 --set8 D5 01
 * @sweep FFFC22 0 0 --set8 D4 00 --set8 D5 05
 * @sweep FFFC22 0 0 --or8 49 04
 * @mutant s/set_anim(self, 0x32u)/set_anim(self, 0x30u)/
 * @mutant s/OBJ_STATE, 0x3Cu)/OBJ_STATE, 0x3Au)/
 * @mutant s/0xFFFC0000u);/0xFFFD0000u);/
 * @mutant s/if (n != 0u) return;/if (n > 1u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_crouch(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BFD6u, call, "sor2_kind22_crouch", 2u)
