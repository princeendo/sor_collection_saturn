/*
 * $010576 sor1_fade_out: no arguments; callers test the count it leaves in $FFFB0C.
 *
 * @sweep FFFB0C 0 0 --set8 FFFB0D 03
 * @sweep FFFB0C 0 0 --set8 FFFB0D 02
 * @mutant s/!= 3u) {/!= 2u) {/
 * @mutant s/>= step) sor1/> step) sor1/
 * @mutant s/| (colour \& rest)/| (colour \& mask)/
 * @mutant s/0xFFFB0Cu, count - 1u/0xFFFB0Cu, count - 2u/
 * @mutant s/at < 0xFFF480u/at < 0xFFF47Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    return sor1_fade_out() == sor1_r16(0xFFFB0Cu);
}

SOR1_PARITY_ENTRY(0x010576u, call, "sor1_fade_out", 0u)
