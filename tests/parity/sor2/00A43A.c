/*
 * $00A43A sor2_area_setup_00a43a ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's area $0E ($FFFD12 = $0E): the scroll locks
 * cleared, the sound $010A, the display on ($00A268), $FFFC68 = $0CA8,
 * the scroll positions set, then the tail from $00A492. Inputs: the
 * caller's D3.B and $00910C's A6 (the area's palette). $00910C's callers
 * read no register it leaves. Work RAM, the sound requests and VDP
 * writes are compared, through the frame waits. Captured on the new
 * route duel-stage-0e (duel.txt with the duel's stage option moved to
 * $0E, Left once): no other route picks area $0E. No mutant on $FFFC22:
 * the tail sets it to $FFA00000 again in the duel ($00A49A).
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-0e
 * @every 1
 * @from 1990
 * @mutant s/sor2_sound_request(0x010Au);/sor2_sound_request(0x010Bu);/
 * @mutant s/    sor2_vdp_display_on();/    (void)0;/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0x0CA8u);/sor2_w16(0xFFFFFC68u, 0x0CA9u);/
 * @mutant s/sor2_w32(0xFFFFFC1Eu, 0x04000000u);/sor2_w32(0xFFFFFC1Eu, 0x04010000u);/
 * @mutant s/sor2_w32(0xFFFFFC1Au, 0xFFA00000u);/sor2_w32(0xFFFFFC1Au, 0xFFA10000u);/
 * @mutant s/sor2_w32(0xFFFFFC26u, 0u);/sor2_w32(0xFFFFFC26u, 0x10000u);/
 * @mutant s/sor2_w8(0xFFFFFC41u, 0u);/sor2_w8(0xFFFFFC41u, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a43a((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A43Au, call, "sor2_area_setup_00a43a", 0u)
