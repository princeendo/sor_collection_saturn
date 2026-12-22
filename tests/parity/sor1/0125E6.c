/*
 * $0125E6 sor1_tilemap_waiting: the map A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFDE60 00 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 00 --setreg A1 FFFFDE60
 * @sweep FFFF00 0 0 --set8 FFDE60 45 --set8 FFDE61 00 --set8 FFDE62 00 --set8 FFDE63 03 --set8 FFDE64 00 --set8 FFDE65 02 --set8 FFDE66 00 --set8 FFDE67 00 --set8 FFDE68 00 --set8 FFDE69 01 --set8 FFDE6A 00 --set8 FFDE6B 02 --set8 FFDE6C 00 --set8 FFDE6D 03 --setreg A1 FFFFDE60
 * @mutant s/- 14u, 0u/- 12u, 0u/
 * @mutant s/if (sor1_r32(map) != 0u) //
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_tilemap_waiting(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0125E6u, call, "sor1_tilemap_waiting", 0u)
