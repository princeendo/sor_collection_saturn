/*
 * $003A14 sor1_frame_time: the object A0. No result.
 *
 * @mutant s/0xCu) \* 2u/0xCu) * 0u/
 * @mutant s/list + sor1_r8(object + 0xAu)/list/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_frame_time(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003A14u, call, "sor1_frame_time", 0u)
