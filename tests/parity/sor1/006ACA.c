/*
 * $006ACA sor1_sound_queue_6aca: the request D7.B. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg D7 C1
 * @mutant s/sor1_sound_queue(request); }/(void)request; }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_sound_queue_6aca((uint8_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x006ACAu, call, "sor1_sound_queue_6aca", 0u)
