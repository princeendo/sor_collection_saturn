/*
 * $01F03C sor2_kind48_throw_low: kind $30 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. Sounds
 * that read the Z80 bus replay and are compared since 2026-12-07; the
 * steps after the throw's sound have mutants. The throw's animation's bit 0 is
 * the thrower's facing ($01F160), so its mutant changes bit 1.
 *
 * @from 126000
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 00 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 01 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 08 --max 16
 * @sweep FFFC22 0 0 --or8 49 04 --max 8
 * @mutant s/0xFFF90000u, 0xFFC80000u, 0x0040u/0xFFF90000u, 0xFFC80000u, 0x0042u/
 * @mutant s/0xFFFE6000u, 0x0001u/0xFFFE6000u, 0x0002u/
 * @mutant s/sor2_w16(self + OBJ_TURN, 0x0009u);/sor2_w16(self + OBJ_TURN, 0x0008u);/
 * @mutant s/sor2_w16(self + OBJ_TURN_STEP, 0xFFFFu);/sor2_w16(self + OBJ_TURN_STEP, 0x0001u);/
 * @mutant s/set_state(self, 0x0028u, 0x0020u);/set_state(self, 0x0028u, 0x0022u);/
 * @mutant s/OBJ_THROWS) + 1u)/OBJ_THROWS) + 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_throw_low(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F03Cu, call, "sor2_kind48_throw_low", 2u)
