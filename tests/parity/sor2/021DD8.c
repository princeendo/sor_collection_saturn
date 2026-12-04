/*
 * $021DD8 sor2_marker_sprite: $021E98 and $021DD8: the object in A5;
 * their caller ($020BDC) reuses only A5 and D6.
 *
 * @every 27
 * @sweep 2 -160 160 --poke 5E 1
 * @sweep 24 -160 160 --poke 5E 1
 * @sweep 1E 0 65280 --step 256 --poke 5E 1
 * @sweep A 0 65280 --step 256 --poke 5E 1
 * @mutant s/y >= 0x1C0u || count/y >= 0x170u || count/
 * @mutant s/0x7Au + sor2_r16/0x7Bu + sor2_r16/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_marker_sprite(in->a[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x021DD8u, call, "sor2_marker_sprite", 5u)
