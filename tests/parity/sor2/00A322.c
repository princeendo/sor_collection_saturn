/*
 * $00A322 sor2_area_setup_00a322 ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's stage 4 area: the scroll locks cleared,
 * the sound $0102, the display on ($00A268), $FFFC68 cleared, then the
 * tail $00A482. Inputs: the caller's D3.B and $00910C's A6 (the area's
 * palette). $00910C's callers read no register it leaves. Work RAM, the
 * sound requests and VDP writes are compared, through the frame waits.
 * Captured on the new route duel-stage-06 (duel.txt with the duel's
 * stage option moved to stage 4, $FFFD12 = 6): no other route picks it.
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-06
 * @every 1
 * @from 1990
 * @mutant s/sor2_sound_request(0x0102u);/sor2_sound_request(0x0112u);/
 * @mutant s/    sor2_vdp_display_on();/    (void)0;/
 * @mutant s/sor2_w8(0xFFFFFC41u, 0u);/sor2_w8(0xFFFFFC41u, 1u);/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0u);/sor2_w16(0xFFFFFC68u, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a322((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A322u, call, "sor2_area_setup_00a322", 0u)
