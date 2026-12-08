/*
 * Three of the duel's area set-ups (M2.2c-coverage): stage $10, areas
 * $0A, $0C and $0E ($FFFD12 on the duel's stage option), targets of
 * $00910C's jump at $009382 (table $0098DC, by area from $00996C) that
 * sor2_area_setup (sor2_flow_area.c) calls. Each keeps the registers
 * around its sound request and display on with MOVEM (for $00910C's
 * D5-D7, which the C tail does not take); $00910C's callers read no
 * register it leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

/* $FFE7B0-$FFEBAF cleared (256 longs), as $00A3AA, $00A3FE do. */
static void clear_e7b0(void) {
    for (uint32_t i = 0; i < 0x100u; i++) sor2_w32(0xFFFFE7B0u + 4u * i, 0u);
}

/*
 * @routine $00A3FA
 *
 * Duel area $0C: $FFE7B0-$FFEBAF cleared, $FFFC72 cleared, the scroll
 * lock $FFFC40 cleared and $FFFC41 = 1, the sound $011A (D1 = 0), the
 * display on ($00A268), $FFFC68 cleared, then the tail $00A482 with the
 * caller's D3.B `d3` and the area's palette `palette` ($00910C's A6).
 */
void sor2_area_setup_00a3fa(uint8_t d3, uint32_t palette) {
    clear_e7b0();
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 1u);
    sor2_sound_request(0x011Au);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A43A
 *
 * Duel area $0E: the scroll locks $FFFC40 and $FFFC41 cleared, the sound
 * $010A (D1 = 0), the display on ($00A268), $FFFC68 = $0CA8, the scroll
 * positions set ($FFFC26 = 0, $FFFC1E = $04000000, $FFFC22 and $FFFC1A =
 * $FFA00000), then the tail from $00A492 (sor2_area_start_tail_a492) with
 * `d3` and `palette` as $00A3FA's.
 */
void sor2_area_setup_00a43a(uint8_t d3, uint32_t palette) {
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 0u);
    sor2_sound_request(0x010Au);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0x0CA8u);
    sor2_w32(0xFFFFFC26u, 0u);
    sor2_w32(0xFFFFFC1Eu, 0x04000000u);
    sor2_w32(0xFFFFFC22u, 0xFFA00000u);
    sor2_w32(0xFFFFFC1Au, 0xFFA00000u);
    sor2_area_start_tail_a492(d3, palette);
}

/*
 * @routine $00A3A6
 *
 * Duel area $0A: $FFE7B0-$FFEBAF cleared, the scroll lock $FFFC40
 * cleared and $FFFC41 = $FF, $FF9800-$FF9FFF filled with the long `d2`
 * (512 longs), $FFFC72 cleared and $FFFC74 = $FFFF, the sound $010D
 * (D1 = 0), the display on ($00A268), $FFFC68 = $0A22, then the tail
 * $00A482 with `d3` and `palette` as $00A3FA's.
 */
void sor2_area_setup_00a3a6(uint8_t d3, uint32_t palette, uint32_t d2) {
    clear_e7b0();
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 0xFFu);
    for (uint32_t i = 0; i < 0x200u; i++) sor2_w32(0xFFFF9800u + 4u * i, d2);
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_w16(0xFFFFFC74u, 0xFFFFu);
    sor2_sound_request(0x010Du);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0x0A22u);
    sor2_area_start_tail(d3, palette);
}
