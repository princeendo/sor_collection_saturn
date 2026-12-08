/*
 * The duel's stage 4 area set-up (M2.2c-coverage): stage $10, area $06
 * ($FFFD12 = 6 on the duel's stage option), a target of $00910C's jump at
 * $009382 (table $0098DC) that sor2_area_setup (sor2_flow_area.c) calls.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

/*
 * @routine $00A322
 *
 * As $00A278 with the sound $0102: the scroll locks $FFFC40 and $FFFC41
 * cleared, the sound $0102 (D1 = 0), the display on ($00A268), $FFFC68
 * cleared, then the tail $00A482 with the caller's D3.B `d3` and the
 * area's palette `palette` ($00910C's A6). The MOVEM around the sound
 * and the display keeps $00910C's D5-D7 for the tail. $00910C's callers
 * read no register it leaves.
 */
void sor2_area_setup_00a322(uint8_t d3, uint32_t palette) {
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 0u);
    sor2_sound_request(0x0102u);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0u);
    sor2_area_start_tail(d3, palette);
}
