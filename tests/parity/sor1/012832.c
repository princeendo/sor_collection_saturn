/*
 * $012832 sor1_table_ff4a: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF4A 11 --set8 FFFF4B 22 --set8 FFFF4C 33 --set8 FFFF4D 44 --set8 FFFF4E 55 --set8 FFFF4F 66
 * @mutant s/0xFFFF4Au, 0u/0xFFFF4Au, 1u/
 * @mutant s/0xFFFF4Au, 0u/0xFFFF4Cu, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    (void)ref;
    sor1_table_ff4a();
    return true;
}

SOR1_PARITY_ENTRY(0x012832u, call, "sor1_table_ff4a", 0u)
