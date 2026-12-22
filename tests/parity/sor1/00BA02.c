/*
 * $00BA02 sor1_byte_map: the cells A1, the place D0, the last column D1 and row D2.
 * No result.
 *
 * @sweep FFFF00 0 0 --setreg D1 1 --setreg D2 2
 * @mutant s/command += 0x800000u/command += 0x400000u/
 * @mutant s/x <= last_column/x < last_column/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_byte_map(in->a[1], (uint16_t)in->d[0], in->d[1] & 0xFFFFu, in->d[2] & 0xFFFFu);
    return true;
}

SOR1_PARITY_ENTRY(0x00BA02u, call, "sor1_byte_map", 0u)
