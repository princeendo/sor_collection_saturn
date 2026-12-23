/*
 * $002C7E sor1_state_set: the player A0, the state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 30 0C --setreg D0 C
 * @sweep FFFF00 0 0 --set8 30 00 --setreg D0 2
 * @sweep FFFF00 0 0 --set8 30 02 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 30 00 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 30 06 --setreg D0 3
 * @sweep FFFF00 0 0 --set8 30 01 --setreg D0 5
 * @sweep FFFF00 0 0 --set8 23 78 --set8 30 00 --setreg D0 2
 * @mutant s/player + 0x30u) == state) return;/player + 0x30u) == 0xFFu) return;/
 * @mutant s/sor1_w8(player + 0x30u, state);/sor1_w8(player + 0x30u, 0u);/
 * @mutant s/0x002F2Cu + state/0x002F2Du + state/
 * @mutant s/    sor1_frame_time(player);//
 * @mutant s/    sor1_state_speed(player);//
 * @mutant s/    sor1_state_flags(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_set(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002C7Eu, call, "sor1_state_set", 0u)
