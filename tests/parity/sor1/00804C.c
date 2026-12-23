/*
 * $00804C sor1_planes_data_clear: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 11 --set8 FFE1FF 22 --set8 FFE200 33 --set8 FFF400 11 --set8 FFF4FF 22 --set8 FFF500 33 --set8 FFDA00 44 --setreg A0 FFFFD900
 * @mutant s/at < 0xFFE200u/at < 0xFFE180u/
 * @mutant s/at < 0xFFE200u/at < 0xFFE280u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_planes_data_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x00804Cu, call, "sor1_planes_data_clear", 0u)
