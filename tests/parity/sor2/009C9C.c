/*
 * $009C9C sor2_area_setup_009c9c ($0098DC's handler, through $00910C's
 * jump at $009382): $FFFC72 cleared, the sound $0117, the scroll locks
 * cleared, then the tail $00A482. Inputs: the caller's D3.B and
 * $00910C's A6 (the area's palette). $00910C's callers read no register
 * it leaves. Work RAM, the sound requests and VDP writes are compared
 * through the frame waits (the route's one call, frame 21430, replays
 * to the return).
 *
 * Dropped mutant: $FFFC72 = 4 instead of 0 was not rejected (the one
 * replay leaves $FFFC72 the same either way; not looked into further).
 *
 * @through-waits
 * @every 1
 * @from 21425
 * @mutant s/sor2_sound_request(0x0117u);/sor2_sound_request(0x0118u);/
 * @mutant s/    locks(0u, 0u);/    locks(0u, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_009c9c((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x009C9Cu, call, "sor2_area_setup_009c9c", 0u)
