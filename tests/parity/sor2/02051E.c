/*
 * $02051E sor2_kind50_leap: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 * Calls that end in a sound request ($0421, $0422, $021D) replay and
 * are compared since 2026-12-07.
 *
 * @from 125200
 * @every 1
 * @sweep 20 -120 120 --step 6
 * @sweep 24 -12 12 --step 1
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 02 --set8 5E FF --set8 5F FF --set8 60 FF --set8 61 00 --set8 2E 00 --set8 2F 01
 * @mutant s/t.dy <= 9u/t.dy <= 8u/
 * @mutant s/t.dx <= 0x5Au/t.dx <= 0x50u/
 * @mutant s/speed + 0x00004000u/speed + 0x00005000u/
 * @mutant s/0xFFFA8000u);/0xFFFB8000u);/
 * @mutant s/SOUND_LAND);/0x0423u);/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, h);/sor2_w32(self + OBJ_HEIGHT, h + 1u);/
 * @mutant s/set_anim(self, 0x38u);/set_anim(self, 0x3Au);/
 * @mutant s/SOUND_LUNGE = 0x021Du/SOUND_LUNGE = 0x021Eu/
 * @mutant s/SOUND_SPRING = 0x0421u/SOUND_SPRING = 0x0423u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, 0x00020000u);/sor2_w32(self + OBJ_SPEED_X, 0x00030000u);/
 * @mutant s/sor2_w16(self + OBJ_LAUNCHED, 1u);/sor2_w16(self + OBJ_LAUNCHED, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x02051Eu, call, "sor2_kind50_leap", 2u)
