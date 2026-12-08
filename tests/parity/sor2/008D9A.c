/*
 * $008D9A sor2_title_letters_in: no registers. It starts with a frame
 * wait, where every replay ends.
 *
 * Not checked: everything after the first frame wait; no capture
 * starts there. The mutant drops that first wait.
 *
 * @through-waits
 * @every 1
 * @mutant s/^        sor2_wait_frames(0u);$/        (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    (void)sor2_title_letters_in();
    return true;
}

SOR2_PARITY_ENTRY(0x008D9Au, call, "sor2_title_letters_in", 0u)
