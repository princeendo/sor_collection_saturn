/*
 * $0082D6 sor1_enigma: the map A0 to work RAM at A1, D0 added. No caller reads A0 after it.
 *
 * @mutant s/(out + i) + add/(out + i)/
 * @mutant s/i < size; i += 2u) sor1_w16/i + 2u < size; i += 2u) sor1_w16/
 * @sweep FFFF00 0 0  --setreg D0 4321
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enigma(in->a[0], in->a[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0082D6u, call, "sor1_enigma", 0u)
