/*
 * $021E98 sor2_effect_sprite: $021E98 and $021DD8: the object in A5;
 * their caller ($020BDC) reuses only A5 and D6.
 *
 * @every 750
 * @sweep 6C 0 5376 --step 256 --set8 6C 0 --or8 49 8 --max 640
 * @sweep 2 -160 160 --or8 49 8 --set8 6C 4
 * @sweep 6 -160 160 --or8 49 8 --set8 6C 4
 * @sweep 20 -160 160 --or8 49 8 --set8 6C 10
 * @sweep 24 -160 160 --or8 49 8 --set8 6C 10
 * @sweep E 0 1 --or8 49 8 --set8 6C 4
 * @sweep 6D 0 65280 --step 256 --or8 49 8 --set8 6C 4
 * @mutant s/if (frame >= 0x0Cu)/if (frame > 0x0Cu)/
 * @mutant s/x = (uint16_t)(x - half);/x = (uint16_t)(x - half + 1u);/
 * @mutant s/if ((life \& 0x80u) != 0u)/if (life == 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_effect_sprite(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x021E98u, call, "sor2_effect_sprite", 5u)
