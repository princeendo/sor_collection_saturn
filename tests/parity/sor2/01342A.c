/*
 * $01342A sor2_kind38_attack_chain: kind $26 in A2 and the dispatcher's
 * D3.B (for $004FB2), from its state table (the pass reads no register
 * it leaves); work RAM is compared. Captures through a $02xx sound
 * request (the hit's, which polls the Z80 bus in the driver) replay like
 * the rest. The sweeps end the animation at each count, landed or
 * not.
 *
 * @from 60700
 * @every 1
 * @sweep C0 0 2 --set8 C0 00 --set8 C1 00 --or8 1E 01 --or8 C2 02 --set8 4A 00 --max 8
 * @sweep C0 0 2 --set8 C0 00 --set8 C1 00 --or8 1E 01 --set8 C2 00 --set8 4A 00 --max 8
 * @mutant s/if (n <= 1u) {/if (n < 1u) {/
 * @mutant s/if (n == 0u) {/if (n != 0u) {/
 * @mutant s/sor2_w8(self + OBJ_CE, 0xFFu);/sor2_w8(self + OBJ_CE, 0x7Fu);/
 * @mutant s/set_state(self, 0x0016u, 0x0032u);/set_state(self, 0x0016u, 0x0030u);/
 * @mutant s/sor2_w8(self + OBJ_CHAIN, (uint8_t)(n + 1u));/sor2_w8(self + OBJ_CHAIN, (uint8_t)(n + 2u));/
 * @mutant s/    clr8(self + OBJ_LANDED, 0x02u);/    clr8(self + OBJ_LANDED, 0x00u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_attack_chain(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01342Au, call, "sor2_kind38_attack_chain", 2u)
