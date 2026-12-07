/*
 * $01CEE0 sor2_kind14_drop_state: the enemy in A2, the dispatcher's
 * D3.B. The dispatcher reads no register it leaves; work RAM is
 * compared. The sweeps take a landing (+$5E at -1 with no Z speed left),
 * level 2 (no attack), and hit (+$49 bit 4, by player 1 at $FFEF00:
 * the freeze, $01CFD0). A hit's reaction makes a sound request that
 * takes the Z80 bus in the driver: those captures do not replay
 * (@unreplayable).
 *
 * @from 16200
 * @every 1
 * @unreplayable
 * @sweep FFFC22 0 0 --set8 5E FF --set8 5F FF --set8 60 FF --set8 61 FF --set8 2E 00 --set8 2F 00 --set8 30 C0 --set8 31 00
 * @sweep FFFC22 0 0 --set8 FFFC6A 00 --set8 FFFC6B 02
 * @sweep FFFC22 0 0 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00
 * @mutant s/vz + 0x4000u/vz + 0x2000u/
 * @mutant s/if ((int32_t)y < 0) return;/if ((int32_t)y < 0xC000) return;/
 * @mutant s/sor2_w16(self + OBJ_COUNT_D0, 2u);/sor2_w16(self + OBJ_COUNT_D0, 3u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x003Eu);/sor2_w16(self + OBJ_STATE, 0x003Cu);/
 * @mutant s/| 0x0030u));/| 0x0032u));/
 * @mutant s/    sor2_twin_hit_freeze(self);//
 * @mutant s/sor2_twin_hit_test_above2(self, d3);/sor2_twin_hit_test(self, d3);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_drop_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CEE0u, call, "sor2_kind14_drop_state", 2u)
