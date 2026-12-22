/*
 * $012AEA sor1_place_3e: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD93E C0 --set8 FFD93F 00 --set8 FFC010 01 --set8 FFC011 23 --set8 FFC012 45 --set8 FFC013 67 --set8 FFC014 00 --set8 FFC015 34 --set8 FFC016 56 --set8 FFC017 78 --set8 FFC018 FF --set8 FFC019 E8 --set8 FFC01A 9A --set8 FFC01B BC --setreg A0 FFD900
 * @mutant s/object + 0x3Eu/object + 0x42u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_place_3e(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x012AEAu, call, "sor1_place_3e", 0u)
