/*
 * $020DF4 sor2_animate: $020DF4: the object in A5; callers ($020BDC)
 * reuse only A5 and D6, and $01101A after it reads only A5.
 *
 * @every 750
 * @sweep 16 -2 2
 * @sweep 18 -2 2
 * @sweep 1E 0 65280 --step 256
 * @sweep 16 -2 2 --poke 48 2 --max 640
 * @mutant s/< 0xFA00u/< 0xF900u/
 * @mutant s/(uint16_t)(position + 6u)/(uint16_t)(position + 4u)/
 * @mutant s/if (timer != 1u)/if (timer != 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_animate(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x020DF4u, call, "sor2_animate", 5u)
