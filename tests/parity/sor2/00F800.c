/*
 * $00F800 sor2_depth_test: self in A2, the object in A3. Its caller reads C alone, compared.
 *
 * @every 1
 * @join-every 1
 * @sweep 24 -2 2 --set8 24 01 --set8 25 00 --set8 6A 00 --set8 6B 00 --setreg A3 FFF700 --set8 FFF724 01 --set8 FFF725 00 --set8 FFF76A 00 --set8 FFF76B 00
 * @mutant s/if ((int16_t)d < 0) return false;/if ((int16_t)d < 1) return false;/
 * @mutant s/return sor2_depth_within(d, half_obj, half_self);/return sor2_depth_within(d, half_obj, half_obj);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_depth_test(in->a[2], in->a[3]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x00F800u, call, "sor2_depth_test", 2u)
