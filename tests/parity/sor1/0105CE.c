/*
 * $0105CE sor1_fade_in: the last colour D6; callers test the count it leaves in $FFFB0C.
 *
 * @sweep FFFB0C 0 0 --set8 FFFB0D 03
 * @sweep FFFB0C 0 0 --set8 FFFB0D 02
 * @mutant s/i <= last; i++, at/i < last; i++, at/
 * @mutant s/\& mask) >= more/\& mask) > more/
 * @mutant s/0xFFFB0Cu, count - 1u/0xFFFB0Cu, count - 2u/
 * @mutant s/more | (colour \& rest)/more | (colour \& mask)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)sor1_fade_in(in->d[6] & 0xFFFFu);
    return true;
}

SOR1_PARITY_ENTRY(0x0105CEu, call, "sor1_fade_in", 0u)
