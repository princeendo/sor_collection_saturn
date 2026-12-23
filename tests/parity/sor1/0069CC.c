/*
 * $0069CC sor1_pickup_taken: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD951 00 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 04 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 01 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 04 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 01 --set8 FFD952 B8 --set8 FFD953 80 --set8 FFD950 05 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 02 --set8 FFD952 B8 --set8 FFD953 80 --set8 FFD950 04 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD951 01 --set8 FFD952 B8 --set8 FFD953 00 --set8 FFD950 01 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 10 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 20 --setreg A0 FFFFD900
 * @mutant s/0x51u) == 0u) return/0x51u) == 1u) return/
 * @mutant s/^    sor1_pickup_give(object, holder_of(object));/    ;/
 * @mutant s/^    sor1_object_end(object);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_pickup_taken(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0069CCu, call, "sor1_pickup_taken", 0u)
