/*
 * $017942 sor1_speed_60_back: the object A0; 4 pixels, as this entry sets. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD960 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD960 01 --setreg A0 FFD900
 * @mutant s/0x60u) == 0u ? 0u - speed/0x60u) != 0u ? 0u - speed/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_speed_60_back(in->a[0], 4u);
    return true;
}

SOR1_PARITY_ENTRY(0x017942u, call, "sor1_speed_60_back", 0u)
