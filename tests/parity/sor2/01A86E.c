/*
 * $01A86E sor2_kind20_leap_back_state: the enemy in A2, the dispatcher's
 * D3.B (for $004FB2). The dispatcher reads no register it leaves; work
 * RAM is compared.
 *
 * No recorded route runs state $30 (M2.2c-coverage): its only writer is
 * the throw in kind $20's grab ($01A838 in $01A798), which no bot let
 * happen. The captures are kind $20's knocked-down state ($01A0C6, the
 * same dispatcher and A2) replayed from $01A86E (@capture-at), the same
 * captures as 01A0C6.c. Every sweep sets the state word to $30. The
 * sweeps: the wait +$4A; the flight before the animation's end facing
 * right and left (+$0F bit 0); the animation's end (it stands).
 *
 * @capture-at 01A0C6
 * @every 2
 * @from 25000
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 30 --set8 4A 03
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 30 --set8 4A 00 --set8 1E 00 --set8 0F 00
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 30 --set8 4A 00 --set8 1E 00 --set8 0F 01
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 30 --set8 4A 00 --or8 1E 01
 * @mutant s/GRAVITY = 0x3000u,/GRAVITY = 0x2000u,/
 * @mutant s/SPEED_X_STEP = 0x4000u,/SPEED_X_STEP = 0x8000u,/
 * @mutant s/if (freeze != 0u) {/if (freeze > 1u) {/
 * @mutant s/OBJ_FACING) \& 0x01u) == 0u) sor2_w32/OBJ_FACING) \& 0x01u) != 0u) sor2_w32/
 * @mutant s/        sor2_enemy_hit_test(self, d3);//
 * @mutant s/sor2_w32(self + OBJ_LIFT, sor2_r32(self + OBJ_SPEED_Z));//
 * @mutant s/sor2_w16(self + OBJ_COUNT, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_leap_back_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A86Eu, call, "sor2_kind20_leap_back_state", 2u)
