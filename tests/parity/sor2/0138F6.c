/*
 * $0138F6 sor2_kind26_hold_end_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948), which reads no register it leaves.
 * The throw's sound request $022E can read the Z80 or YM bus; those
 * captures replay and are compared since 2026-12-07. The sweeps and
 * mutants cover the count down, standing, and the throw ($013926-$013952,
 * the last sweep: self holding the player at $FFEF00, which is held).
 *
 * @route 2p-ms-air
 * @from 64200
 * @every 1
 * @sweep D0 -1 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 00 --set8 CF 05
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 10
 * @mutant s/sor2_w16(self + OBJ_10, 0xFFFFu);//
 * @mutant s/if (wait != 0u) return;/if (wait != 1u) return;/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 * @mutant s/| 0x80u) \& ~0x30u)/| 0x00u) \& ~0x30u)/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x01u);/set8(self + OBJ_FLAGS_DE, 0x02u);/
 * @mutant s/set8(held + OBJ_FLAGS_48, 0x80u);/set8(held + OBJ_FLAGS_48, 0x40u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x30u);/sor2_w16(self + OBJ_STATE, 0x32u);/
 * @mutant s/SOUND_THROW = 0x022Eu/SOUND_THROW = 0x022Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_hold_end_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0138F6u, call, "sor2_kind26_hold_end_state", 2u)
