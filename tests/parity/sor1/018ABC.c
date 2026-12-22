/*
 * $018ABC sor1_score_send: player 1's; $018AC8, its other entry, is player 2's.
 *
 * @sweep FFFF00 0 0 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56
 * @sweep FFFF00 0 0 --set8 FFFF09 98 --set8 FFFF0A 70 --set8 FFFF0B 60
 * @mutant s/: 0xFFFF09u/: 0xFFFF0Au/
 * @mutant s/: 0x508A0003u/: 0x508C0003u/
 * @mutant s/i < 3u; i++) sor1_digits/i < 2u; i++) sor1_digits/
 * @mutant s/0x07DBu/0x07DCu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_score_send(false);
    return true;
}

SOR1_PARITY_ENTRY(0x018ABCu, call, "sor1_score_send", 0u)
