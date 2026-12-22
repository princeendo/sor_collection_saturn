/*
 * $00AD2A sor1_ground_here: the object A0; the kind D7, its height D6.
 *
 * @mutant s/object, 0u, 0u, 0u, height/object, 8u, 0u, 0u, height/
 * @mutant s/object, 0u, 0u, 0u, height/object, 0u, 8u, 0u, height/
 * @mutant s/object, 0u, 0u, 0u, height/object, 0u, 0u, 0x100u, height/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t height;
    const uint8_t kind = sor1_ground_here(in->a[0], &height);
    return kind == (ref->end.d[7] & 0xFFFFu) && height == (ref->end.d[6] & 0xFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD2Au, call, "sor1_ground_here", 0u)
