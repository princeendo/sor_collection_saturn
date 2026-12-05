/*
 * $0141E2 sor2_kind8_wield_state: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $013A5A state $22),
 * which reads no register it leaves. A target farther than $78 across
 * with +$D4 zero leaps at it through $00F618. Animation $38 has an attack
 * box for kinds 8 and $0A, so $0048E6 never reads D3.B here: no mutant
 * can tell `d3` apart.
 *
 * @every 1
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 01 --or8 32 01 --max 64
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 01 --set8 32 00 --max 64
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 01 --set8 32 00 --or8 FFF700 01 --or8 FFF780 01 --or8 FFF800 01 --or8 FFF880 01 --or8 FFF900 01 --or8 FFF980 01 --max 64
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 03 --set8 D4 00 --set8 D5 01 --max 64
 * @sweep 20 -130 130 --step 2 --set8 D4 00 --set8 D5 00 --set8 D0 00 --set8 D1 00 --set8 DC 00 --set8 DD 00 --max 16
 * @sweep 24 -16 16 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 00 --or8 32 01 --setreg D3 0 --max 32
 * @sweep 20 -40 40 --step 2 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 00 --set8 DC 00 --set8 DD 00 --or8 32 01 --setreg D3 7F --max 16
 * @sweep 20 -40 40 --step 2 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 06 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --set8 D0 00 --set8 D1 00 --set8 D4 00 --set8 D5 00 --set8 DC 00 --set8 DD 00 --or8 32 01 --setreg D3 7F --max 16
 * @mutant s/HOLD_RANGE_X = 0x78u/HOLD_RANGE_X = 0x70u/
 * @mutant s/set_anim(self, 0x36u);/set_anim(self, 0x34u);/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 1u);/sor2_w16(self + OBJ_WAIT, 2u);/
 * @mutant s/HELD_TAG = 0x0220u/HELD_TAG = 0x0221u/
 * @mutant s/sor2_w32(self + OBJ_LAST_SPEED_Z, sor2_r32(self + OBJ_SPEED_Z));//
 * @mutant s/set_anim(self, 0x38u);/set_anim(self, 0x3Au);/
 * @mutant s/LEAP_CROUCH = 0x28u/LEAP_CROUCH = 0x29u/
 * @mutant s/(int32_t)aim.x >> 1/(int32_t)aim.x >> 2/
 * @mutant s/sor2_random_below(LEAP_WAIT) + LEAP_WAIT/sor2_random_below(LEAP_WAIT) + 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind8_wield_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0141E2u, call, "sor2_kind8_wield_state", 2u)
