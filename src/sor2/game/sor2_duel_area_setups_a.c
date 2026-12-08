/*
 * The duel's area set-ups for its stage options 2, 4 and 8
 * (M2.2c-coverage): stage $10, area $FFFD12 = 2, 4 or 8, targets
 * of $00910C's jump at $009382 (table $0098DC) that sor2_area_setup
 * (sor2_flow_area.c) calls. Each keeps $00910C's registers with a MOVEM
 * around its work and ends in the tail $00A482 (sor2_area_start_tail)
 * with the caller's D3.B `d3` and the area's palette `palette` ($00910C's
 * A6). $00910C's callers read no register it leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    HSCROLL_TABLE = 0xFFFFE7B0u, /* 256 longs: the line scroll table */
    PLANE_BUFFER = 0xFFFF9800u,  /* 512 longs that $00A34C fills with D2 */
};

/*
 * @routine $00A2A0
 *
 * Duel stage option 2: $FFFC72 cleared, the sound $0117 (D1 = 0), the
 * display on ($00A268), $FFFC68 cleared, the scroll locks $FFFC40 and
 * $FFFC41 cleared, then the tail $00A482.
 */
void sor2_area_setup_00a2a0(uint8_t d3, uint32_t palette) {
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_sound_request(0x0117u);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0u);
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A2CC
 *
 * Duel stage option 4: the line scroll table $FFE7B0 cleared (256
 * longs), then 20 longs cleared from `a1`, $00910C's A1: the end of what
 * the area's third stream unpacked at $FF0000 (the original's second
 * loop writes through (A1)+, not the A0 = $FFEBB0 it sets; area 4's
 * third stream is never 0, so A1 is always that end). Then $FFFC72,
 * $FFFC66 and the long $FFFC74 cleared, the scroll locks $FFFC40 and
 * $FFFC41 set ($FF), the sound $0116 (D1 = 0), the display on ($00A268),
 * $FFFC68 cleared and the tail $00A482.
 */
void sor2_area_setup_00a2cc(uint8_t d3, uint32_t palette, uint32_t a1) {
    for (uint32_t i = 0; i < 0x100u; i++) sor2_w32(HSCROLL_TABLE + 4u * i, 0u);
    for (uint32_t i = 0; i < 0x14u; i++) sor2_w32(a1 + 4u * i, 0u);
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_w16(0xFFFFFC66u, 0u);
    sor2_w32(0xFFFFFC74u, 0u);
    sor2_w8(0xFFFFFC40u, 0xFFu);
    sor2_w8(0xFFFFFC41u, 0xFFu);
    sor2_sound_request(0x0116u);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A34C
 *
 * Duel stage option 8: the line scroll table $FFE7B0 cleared (256
 * longs), $FFFC72 cleared, $FFFC74 = $FFFF and $FFFC72 cleared again,
 * the scroll lock $FFFC40 cleared and $FFFC41 set ($FF), 512 longs at
 * $FF9800 filled with `d2`, $00910C's D2 (its low word $FFFF, as area 8
 * draws both planes; its upper word what reached $00910C or its frame
 * waits' linked placement left: sor2_area_setup), the sound $0106 (D1 =
 * 0), the display on ($00A268), $FFFC68 = $0200 (after the MOVEM
 * restore) and the tail $00A482.
 */
void sor2_area_setup_00a34c(uint8_t d3, uint32_t palette, uint32_t d2) {
    for (uint32_t i = 0; i < 0x100u; i++) sor2_w32(HSCROLL_TABLE + 4u * i, 0u);
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_w16(0xFFFFFC74u, 0xFFFFu);
    sor2_w16(0xFFFFFC72u, 0u);
    sor2_w8(0xFFFFFC40u, 0u);
    sor2_w8(0xFFFFFC41u, 0xFFu);
    for (uint32_t i = 0; i < 0x200u; i++) sor2_w32(PLANE_BUFFER + 4u * i, d2);
    sor2_sound_request(0x0106u);
    sor2_vdp_display_on();
    sor2_w16(0xFFFFFC68u, 0x0200u);
    sor2_area_start_tail(d3, palette);
}
