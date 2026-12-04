/*
 * $010DB8 sor2_drop_to_shadow: the object in A2. A state handler; its
 * callers ($00B47A, $00B516) read no register it leaves, so only work RAM
 * is compared.
 *
 * @every 57
 * @sweep 20 -480 480 --step 4
 * @sweep FFFC22 -480 480 --step 4
 * @mutant s/screen_x >= -0x20 \&\&/screen_x >= -0x1F \&\&/
 * @mutant s/screen_x <= 0x160)/screen_x <= 0x15F)/
 * @mutant s/| 0x16u)/| 0x14u)/
 * @mutant s/sor2_w32(self + OBJ_OFFSET_X, 0u);//
 * @mutant s/\& ~0x80u)/\& ~0x40u)/
 * @mutant s/OBJ_TIMER_72, 0x3Cu)/OBJ_TIMER_72, 0x3Bu)/
 * @mutant s/(sor2_r16(CAMERA_X) + /(/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_drop_to_shadow(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010DB8u, call, "sor2_drop_to_shadow", 2u)
