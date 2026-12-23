/*
 * $00693C sor1_pickup_start_quarter: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD930 00 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 BF --set8 FFD930 01 --set8 FFD908 00 --set8 FFD909 00 --set8 FFD934 99 --set8 FFFF03 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFD950 99 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 D9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @mutant s/object, 1u, 0x06F2C0u/object, 2u, 0x06F2C0u/
 * @mutant s/0x06F2C0u/0x06FD42u/
 * @mutant s/^    sor1_list_leave(object);$/    ;/
 * @mutant s/^    sor1_stage_flags(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_pickup_start_quarter(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00693Cu, call, "sor1_pickup_start_quarter", 0u)
