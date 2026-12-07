/*
 * $01FCFC sor2_kind32_holding: the enemy in A2, from kind $32's state
 * table (the pass reads nothing it leaves); work RAM is compared.
 * The throw requests sound $021D, which polls the Z80 bus in the
 * driver; it replays like the rest. None of the route's captures
 * throws, so a sweep runs the count out while it holds (+$49 bit 5)
 * player 1 ($FFEF00, its bit 4 set), both +$49 bits 7 set, and the
 * throw has mutants.
 *
 * @route 1p-brawl
 * @from 155310
 * @every 1
 * @sweep 48 0 0 --set8 49 00
 * @sweep 48 0 0 --set8 49 10
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 A0 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 90 --max 16
 * @mutant s/(sor2_r16(self + OBJ_D0) - 1u)/(sor2_r16(self + OBJ_D0) - 2u)/
 * @mutant s/| 0x80u) \& ~0x30u)/| 0x80u) \& ~0x20u)/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u)/OBJ_FLAGS_49) \& 0x20u) == 0u)/
 * @mutant s/SOUND_THROW = 0x021Du/SOUND_THROW = 0x021Eu/
 * @mutant s/sor2_w32(self + OBJ_RISE, 0xFFFD0000u);/sor2_w32(self + OBJ_RISE, 0xFFFE0000u);/
 * @mutant s/set8(held + OBJ_FLAGS_48, 0x80u);//
 * @mutant s/clear8(held + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x01u);//
 * @mutant /^void sor2_kind32_holding/,/^}/s/| 0x40u));/| 0x42u));/
 * @mutant /^void sor2_kind32_holding/,/^}/s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_holding(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01FCFCu, call, "sor2_kind32_holding", 2u)
