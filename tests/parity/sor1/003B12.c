/*
 * $003B12 sor1_frame_box: the object A0. No result.
 *
 * @mutant s/? 3u : 1u/? 1u : 1u/
 * @mutant s/0xAu) \* 2u/0xAu) * 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_frame_box(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003B12u, call, "sor1_frame_box", 0u)
