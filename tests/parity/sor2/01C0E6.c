/*
 * $01C0E6 sor2_kind22_recover: the enemy in A2. The dispatcher reads no
 * register it leaves; work RAM is compared.
 *
 * The sweeps: the animation's end (+$1E bit 0) and not; hit and held
 * before it.
 *
 * @every 1
 * @from 34500
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 1E 00
 * @sweep FFFC22 0 0 --set8 1E 00 --or8 49 04
 * @sweep FFFC22 0 0 --set8 1E 00 --or8 49 10
 * @mutant s/set_anim(self, 0x00u);/set_anim(self, 0x02u);/
 * @mutant s/if (last_frame(self)) {/if (!last_frame(self)) {/
 * @mutant s/(void)sor2_hold_reaction(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_recover(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C0E6u, call, "sor2_kind22_recover", 2u)
