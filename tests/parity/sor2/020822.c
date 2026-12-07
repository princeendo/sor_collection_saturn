/*
 * $020822 sor2_kind58_build_chain_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0207F2 state $14), which reads no register
 * it leaves. Its tail runs $02099C once with the D3.B $0208C4 leaves.
 * The route calls it once; the sweeps take the other paths: six and
 * seven effect slots free, +$C0 not 0 on entry, and a Y with a
 * fraction (D3.B is 0 without one).
 *
 * @from 40100
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFA60 00 --set8 FFFA61 01 --set8 FFFA80 00 --set8 FFFA81 01 --set8 FFFAA0 00 --set8 FFFAA1 01 --set8 FFFAC0 00 --set8 FFFAC1 01 --set8 FFFAE0 00 --set8 FFFAE1 01 --set8 FFFB00 00 --set8 FFFB01 01 --set8 FFFB20 00 --set8 FFFB21 01 --set8 FFFB40 00 --set8 FFFB41 00 --set8 FFFB60 00 --set8 FFFB61 00 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @sweep FFFC22 0 0 --set8 FFFA60 00 --set8 FFFA61 01 --set8 FFFA80 00 --set8 FFFA81 01 --set8 FFFAA0 00 --set8 FFFAA1 01 --set8 FFFAC0 00 --set8 FFFAC1 01 --set8 FFFAE0 00 --set8 FFFAE1 01 --set8 FFFB00 00 --set8 FFFB01 01 --set8 FFFB20 00 --set8 FFFB21 00 --set8 FFFB40 00 --set8 FFFB41 00 --set8 FFFB60 00 --set8 FFFB61 00 --set8 FFFB80 00 --set8 FFFB81 00 --set8 FFFBA0 00 --set8 FFFBA1 00 --set8 FFFBC0 00 --set8 FFFBC1 00 --set8 FFFBE0 00 --set8 FFFBE1 00
 * @sweep FFFC22 0 0 --set8 C0 00 --set8 C1 05
 * @sweep FFFC22 0 0 --set8 26 5A --set8 27 C8
 * @mutant s/CHAIN_LINKS = 7u/CHAIN_LINKS = 6u/
 * @mutant s/< CHAIN_LINKS) return;/< 8u) return;/
 * @mutant s/START_HEIGHT = 0xFFC00000u/START_HEIGHT = 0xFFB00000u/
 * @mutant s/STATE_WAIT = 0x18u/STATE_WAIT = 0x16u/
 * @mutant s/OBJ_FLAGS_49) \& ~0x80u)/OBJ_FLAGS_49) \& ~0x40u)/
 * @mutant s/    sor2_w16(self + OBJ_SOUND_WAIT, 0u);//
 * @mutant s/(CHAIN_END_Y - y) >> 3)/(CHAIN_END_Y - y) >> 4)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_build_chain_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020822u, call, "sor2_kind58_build_chain_state", 2u)
