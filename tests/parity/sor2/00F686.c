/*
 * $00F686 sor2_random_below8: n in D0.W. Its callers read D0.W (some with
 * D0's upper word, which it keeps); D0.W is compared. The sweep gives n
 * values the route does not, 0 and above $FF among them.
 *
 * @every 20
 * @sweep FFFC22 0 0 --setreg D0 0
 * @sweep FFFC22 0 0 --setreg D0 1FF
 * @sweep FFFC22 0 0 --setreg D0 FF
 * @sweep FFFC22 0 0 --setreg D0 100
 * @mutant s/n \&= 0xFFu;/n \&= 0x1FFu;/
 * @mutant s/return n == 0u ? 0u : scaled(n);/return scaled(n);/
 * @mutant s/n) >> 16)/n) >> 15)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_random_below8((uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00F686u, call, "sor2_random_below8", 2u)
