/*
 * $0125FA sor1_tilemap_2: no argument, no result.
 *
 * @mutant s/sor1_tilemaps(2u)/sor1_tilemaps(3u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_tilemap_2();
    return true;
}

SOR1_PARITY_ENTRY(0x0125FAu, call, "sor1_tilemap_2", 0u)
