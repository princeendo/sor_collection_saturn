/*
 * $00C900 sor2_leap_kind4: the object in A2. Its callers ($00B47A,
 * $00B516) read no register it leaves; work RAM and the port writes of
 * $001BB8 are compared.
 *
 * @every 3
 * @sweep 18 -2 2
 * @sweep 0E -4 4
 * @sweep 18 -1 1 --or8 1E 01 --or8 49 20 --or8 9B 01
 * @sweep 5E -4 4 --set8 47 01
 * @sweep 18 -2 2 --or8 0F 01 --or8 49 80
 * @sweep 2E -3 3
 * @mutant s/LEAP_POINTS = 0x00C97Bu/LEAP_POINTS = 0x00C97Au/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, 0u);//
 * @mutant s/OBJ_FRAME) != 1u/OBJ_FRAME) != 2u/
 * @mutant s/LEAP_STEP = 0x18000u/LEAP_STEP = 0x10000u/
 * @mutant s/back ? x - 2u \* LEAP_STEP : x/x/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/if ((next \& 0x80000000u) != 0u || /if (/
 * @mutant s/ || (sor2_r32(self + OBJ_HEIGHT) \& 0x80000000u) != 0u) return;/) return;/
 * @mutant s/OBJ_KIND) != 4u/OBJ_KIND) != 6u/
 * @mutant s/< 0x4Eu/< 0x4Cu/
 * @mutant s/OBJ_FRAME) > 3u) {/OBJ_FRAME) > 2u) {/
 * @mutant s/0x01u) != 0u);$/0x01u) == 0u);/
 * @mutant s/\& ~0x30u)/\& ~0x10u)/
 * @mutant s/clear8(self + OBJ_FLAGS_9B, 0x01u);//
 * @mutant s/sor2_w32(self + OBJ_X_SPEED, 0u);//
 * @mutant s/clear8(self + OBJ_FLAGS_49, 0x80u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_leap_kind4(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C900u, call, "sor2_leap_kind4", 2u)
