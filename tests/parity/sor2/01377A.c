/*
 * $01377A sor2_kind26_ratio: D4.W / D5.W as a 16.16 fraction. Its callers
 * ($01363A, $013650) read D4 alone, which is compared.
 *
 * @from 60430
 * @every 1
 * @sweep FFFC22 0 0 --setreg D5 0
 * @sweep FFFC22 0 0 --setreg D4 52 --setreg D5 29
 * @sweep FFFC22 0 0 --setreg D4 FFFF --setreg D5 3
 * @mutant s|(uint16_t)((rem << 16) / den)|(uint16_t)((rem << 15) / den)|
 * @mutant s|return whole << 16|return whole << 15|
 * @mutant s|if (den == 0u) return num;|if (den == 0u) return 0u;|
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind26_ratio((uint16_t)in->d[4], (uint16_t)in->d[5]) == ref->end.d[4];
}

SOR2_PARITY_ENTRY(0x01377Au, call, "sor2_kind26_ratio", 2u)
