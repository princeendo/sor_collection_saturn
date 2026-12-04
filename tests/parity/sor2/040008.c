/*
 * $040008 sor2_sound_request: the platform boundary's own check, not a
 * lift. The reference runs the driver's request entry; the candidate is
 * sor2_sound_request (tests/parity/sor2_boundary.c), which runs the same
 * entry on the interpreter over g_wram, here at the reference's entry A7.
 * Run it with ENTRIES="040008"; it has no source to mutate.
 *
 * @every 24
 * @unreplayable
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_parity_boundary_at(in->a[7]);
    sor2_sound_request((uint16_t)in->d[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x040008u, call, "sor2_sound_request", 5u)
