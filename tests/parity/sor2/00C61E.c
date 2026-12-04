/*
 * $00C61E sor2_wait_to_enter: the object in A2. A state handler; its
 * callers ($00B47A, $00B516) read no register it leaves, so only work RAM
 * is compared.
 *
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01
 * @sweep 1E 0 0 --or8 1E 01 --or8 49 20 --or8 0F 02
 * @mutant s/\& 0x01u) == 0u/\& 0x02u) == 0u/
 * @mutant s/| 0x80u) \& ~0x20u)/| 0x80u))/
 * @mutant s/OBJ_STATE, 2u)/OBJ_STATE, 4u)/
 * @mutant s/OBJ_ANIM) \& 1u)/OBJ_ANIM) \& 3u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_wait_to_enter(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C61Eu, call, "sor2_wait_to_enter", 2u)
