/*
 * $022EC0 sor2_ending_draw_picture: no inputs; its caller reads no
 * register it leaves. Replays run through its frame wait to the return:
 * work RAM, the port writes and the number of waits are compared.
 *
 * @from 131170
 * @every 1
 * @through-waits
 * @mutant s/0x5B800001u);/0x5B800003u);/
 * @mutant s/sor2_wait_frames(8u);/sor2_wait_frames(7u);/
 * @mutant s/0x63940003u, 0x11u/0x63940003u, 0x10u/
 * @mutant s/0x0Bu, 0x22DCu/0x0Bu, 0x22DDu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_draw_picture();
    return true;
}

SOR2_PARITY_ENTRY(0x022EC0u, call, "sor2_ending_draw_picture", 0u)
