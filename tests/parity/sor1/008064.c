/*
 * $008064 sor1_tilemap: the block at A1; $0125F0 reads A1, the address after it.
 *
 * @mutant s/be16(head + 4) + 1u/be16(head + 4)/
 * @mutant s/be16(head + 6) + 1u/be16(head + 6)/
 * @mutant s/command += 0x800000u/command += 0x400000u/
 * @mutant s/    return map;/    return map + 2u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_tilemap(in->a[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x008064u, call, "sor1_tilemap", 0u)
