/*
 * $0124A2 sor2_kind36_attack_chain: kind $24 in A2 and the dispatcher's
 * D3.B (for $004FB2), from its state table (the pass reads no register
 * it leaves); work RAM is compared. Captures through a $02xx sound
 * request (the hit's, which polls the Z80 bus in the driver) replay like
 * the rest. The sweeps end the animation at each count, landed,
 * and mid-animation with +$49's landed bit set.
 *
 * @from 75700
 * @every 1
 * @sweep D0 0 2 --set8 D0 00 --set8 D1 00 --or8 1E 01 --or8 C2 02 --set8 4A 00 --max 8
 * @sweep D0 0 2 --set8 D0 00 --set8 D1 00 --or8 1E 01 --set8 C2 00 --set8 4A 00 --max 8
 * @sweep FFFC22 0 0 --or8 49 02 --set8 C2 00 --max 16
 * @mutant s/if (n <= 1u) {/if (n < 1u) {/
 * @mutant s/if (n == 0u) {/if (n != 0u) {/
 * @mutant s/sor2_sound_request(SOUND_CHAIN1);/sor2_sound_request(SOUND_CHAIN2);/
 * @mutant s/set_state(self, 0x0018u, 0x0034u);/set_state(self, 0x0018u, 0x0036u);/
 * @mutant s/if ((sor2_r8(self + OBJ_HIT) \& 0x02u) != 0u) or8/if ((sor2_r8(self + OBJ_HIT) \& 0x04u) != 0u) or8/
 * @mutant s/    clr8(self + OBJ_LANDED, 0x02u);/    clr8(self + OBJ_LANDED, 0x00u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind36_attack_chain(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0124A2u, call, "sor2_kind36_attack_chain", 2u)
