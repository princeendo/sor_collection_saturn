/*
 * $013954 sor2_kind38_turn_back: kind $26 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. The
 * stage 6 sounds ($013A34) may poll the Z80 bus in the driver; those
 * captures replay like the rest, so the writes after them have mutants.
 * The sweeps end the animation (with +$49 bits 4 and 5 set) and set +$49 bit 7.
 *
 * The turn back's clears of the count and +$CE have no mutant: no capture
 * or sweep reaches a later read of them (re-check 2026-12-07).
 *
 * @route 2p-ms-air
 * @from 64000
 * @every 1
 * @sweep FFFC22 0 0 --or8 1E 01 --max 16
 * @sweep FFFC22 0 0 --or8 1E 01 --or8 49 30 --max 16
 * @sweep FFFC22 0 0 --or8 49 80 --max 16
 * @mutant s/sor2_w8(self + OBJ_CB, 0xB4u);/sor2_w8(self + OBJ_CB, 0xB5u);/
 * @mutant s/(sor2_r16(self + OBJ_ANIM) ^ 1u)/(sor2_r16(self + OBJ_ANIM) ^ 0u)/
 * @mutant s/clr8(self + OBJ_HIT, 0x30u);/clr8(self + OBJ_HIT, 0x10u);/
 * @mutant s/    clr8(self + OBJ_HIT, 0x80u);/    clr8(self + OBJ_HIT, 0x00u);/
 * @mutant s/clr8(self + OBJ_DE, 0x01u);/clr8(self + OBJ_DE, 0x02u);/
 * @mutant /^void sor2_kind38_turn_back/,/^}/s/or8(self + OBJ_HIT, 0x80u);//
 * @mutant /^void sor2_kind38_turn_back/,/^}/s/set_state(self, 0x0002u, 0x0000u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_turn_back(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013954u, call, "sor2_kind38_turn_back", 2u)
