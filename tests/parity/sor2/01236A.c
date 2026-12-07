/*
 * $01236A sor2_kind24_hold: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $011DB0 states $1A and $1C), which reads no register it
 * leaves; work RAM is compared. The count's end requests the sound
 * $022F, which reads the Z80 bus in the driver; those captures replay
 * and are compared since 2026-12-07. The sweeps let go (+$49 bit 5
 * clear), keep counting (+$D0 above 1) and end the count (+$D0 = 1:
 * the new count from $FFFC6A, state $2E, animation $30, the sound).
 *
 * @every 1
 * @from 75300
 * @sweep FFFC22 0 0 --set8 49 10 --set8 C3 12 --set8 C4 34 --set8 CE 56 --set8 CF 78
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01
 * @mutant s/OBJ_MOVE_D0) - 1u)/OBJ_MOVE_D0) - 2u)/
 * @mutant s/sor2_w8(self + OBJ_C3, 0u);//
 * @mutant s/sor2_w8(self + OBJ_C4, 0u);//
 * @mutant s/\& ~0x30u)/\& ~0x20u)/
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) != 0u/OBJ_FLAGS_49) \& 0x20u) != 0u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/(sor2_r16(LEVEL) >> 2) + 2u)/(sor2_r16(LEVEL) >> 1) + 2u)/
 * @mutant s/(sor2_r16(LEVEL) >> 2) + 2u)/(sor2_r16(LEVEL) >> 2) + 3u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Eu);/sor2_w16(self + OBJ_STATE, 0x2Cu);/
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/SOUND_HOLD = 0x022Fu/SOUND_HOLD = 0x0230u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01236Au, call, "sor2_kind24_hold", 2u)
