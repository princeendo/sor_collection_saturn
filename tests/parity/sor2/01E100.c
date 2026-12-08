/*
 * $01E100 sor2_kind2c_chain_up_state: kind $2C in A2, from its state
 * table (the pass reads no register it leaves); work RAM is compared.
 * No M2.2a route runs it: 1p-kind2c-jump-hold jumps in place beside two
 * kind $2C of levels 6 and 7 in Stage 7, and from level 5 they shoot the
 * chain up at a player off the ground (move kind $0C, then state $1A).
 * The sweep steps +$D0 through both spreads and past $13 (the end),
 * with +$CE 5 (the route leaves it 0) so its clearing shows.
 *
 * @route 1p-kind2c-jump-hold
 * @from 149100
 * @every 2
 * @sweep D0 0 20 --set8 D0 00 --set8 D1 00 --set8 CF 05 --max 2
 * @mutant s/if (n <= 9u) {/if (n <= 8u) {/
 * @mutant s/} else if (n <= 0x13u) {/} else if (n <= 0x12u) {/
 * @mutant s/(9u - n) << 1/(10u - n) << 1/
 * @mutant s/(n - 0x0Au) << 1/(n - 0x09u) << 1/
 * @mutant s/SPREAD_X = 0x0128u/SPREAD_X = 0x0100u/
 * @mutant s/SPREAD_Y = 0x0159u/SPREAD_Y = 0x0140u/
 * @mutant s/REACH_Y = 0x0080u/REACH_Y = 0x0081u/
 * @mutant s/(d >> 2)/(d >> 1)/
 * @mutant s/sor2_free_slot_chain(self);//
 * @mutant s/sor2_chain_hit_probe(self, part);//
 * @mutant s/sor2_w16(self + OBJ_CE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_chain_up_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E100u, call, "sor2_kind2c_chain_up_state", 2u)
