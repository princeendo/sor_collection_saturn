/*
 * $00A3FA sor2_area_setup_00a3fa ($0098DC's handler, through $00910C's
 * jump at $009382): the duel's area $0C ($FFFD12 = $0C): $FFE7B0-$FFEBAF
 * and $FFFC72 cleared, the scroll locks set ($FFFC40 = 0, $FFFC41 = 1),
 * the sound $011A, the display on ($00A268), $FFFC68 cleared, then the
 * tail $00A482. Inputs: the caller's D3.B and $00910C's A6 (the area's
 * palette). $00910C's callers read no register it leaves. Work RAM, the
 * sound requests and VDP writes are compared, through the frame waits.
 * Captured on the route duel-stage-0c-p2-ko (duel.txt with the duel's
 * stage option moved to $0C, then player 2 knocks player 1 out): the
 * duel's start and the next round's set-up both run it; no other route
 * picks area $0C. Both captures find $FFE7B0-$FFEBAF already clear, so a
 * sweep sets its first and last bytes for the clearing's mutant. The
 * clearing loop itself is sor2_area_clear_line_scroll in
 * sor2_area_setups.c, outside this routine's file, so no mutant here
 * changes its bound.
 *
 * @through-waits
 * @through-dma
 * @route duel-stage-0c-p2-ko
 * @every 1
 * @from 1990
 * @sweep FFFC22 0 0 --set8 FFE7B0 5A --set8 FFEBAF A5
 * @mutant s/sor2_sound_request(0x011Au);/sor2_sound_request(0x011Bu);/
 * @mutant s/    sor2_vdp_display_on();/    (void)0;/
 * @mutant s/sor2_w8(0xFFFFFC41u, 1u);/sor2_w8(0xFFFFFC41u, 0xFFu);/
 * @mutant s/sor2_w16(0xFFFFFC72u, 0u);/sor2_w16(0xFFFFFC72u, 1u);/
 * @mutant s/sor2_w16(0xFFFFFC68u, 0u);/sor2_w16(0xFFFFFC68u, 1u);/
 * @mutant /^void sor2_area_setup_00a3fa/,/^}/s/    sor2_area_clear_line_scroll();/    (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup_00a3fa((uint8_t)in->d[3], in->a[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x00A3FAu, call, "sor2_area_setup_00a3fa", 0u)
