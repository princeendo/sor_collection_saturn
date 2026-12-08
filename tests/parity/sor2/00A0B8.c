/*
 * $00A0B8 sor2_area_setup_00a0b8 ($0098DC's handler, through $00910C's
 * jump at $009382): the sound $0108, the long $FFFC74 = $8000, $FFFC41
 * cleared, then the tail $00A482. Inputs: the caller's D3.B and
 * $00910C's A6 (the area's palette). $00910C's callers read no register
 * it leaves. Work RAM, the sound requests and VDP writes are compared,
 * through the frame waits.
 *
 * @through-waits
 * @every 1
 * @from 54295
 * @mutant s/sor2_sound_request(0x0108u);/sor2_sound_request(0x0109u);/
 * @mutant s/sor2_w32(LIMIT_NEXT, 0x00008000u);/sor2_w32(LIMIT_NEXT, 0x00018000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a0b8((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A0B8u, call, "sor2_area_setup_00a0b8", 0u)
