/*
 * $00A2A0 sor2_area_setup_00a2a0 ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's stage option 2 area: $FFFC72 cleared, the
 * sound $0117, the display on ($00A268), $FFFC68 and the scroll locks
 * cleared, then the tail $00A482. Inputs: the caller's D3.B and
 * $00910C's A6 (the area's palette). $00910C's callers read no register
 * it leaves. Work RAM, the sound requests and VDP writes are compared,
 * through the frame waits. Captured on the new route duel-stage-02
 * (duel.txt with the duel's stage option moved once, $FFFD12 = 2): no
 * other route picks it. No mutant on $FFFC72: a mutant that writes 1
 * there is not rejected, as the frames of the tail's fade-in write it
 * again before the return.
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-02
 * @every 1
 * @from 1990
 * @mutant s/sor2_sound_request(0x0117u);/sor2_sound_request(0x0116u);/
 * @mutant s/    sor2_vdp_display_on();/    (void)0;/
 * @mutant s/sor2_w8(0xFFFFFC41u, 0u);/sor2_w8(0xFFFFFC41u, 1u);/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0u);/sor2_w16(0xFFFFFC68u, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a2a0((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A2A0u, call, "sor2_area_setup_00a2a0", 0u)
