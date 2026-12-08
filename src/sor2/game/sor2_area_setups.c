/*
 * The area set-up handlers of stages 2 to 8 and the duel (M2.2c): the
 * targets of $00910C's jump at $009382 (table $0098DC) that
 * sor2_area_setup (sor2_flow_area.c) calls. Each gets the caller's D3.B
 * (`d3`) and the area's palette (`palette`, $00910C's A6) where it goes
 * on to the shared tail at $00A482 (sor2_area_start_tail), which reads
 * them; $00910C also sets D5.W = 0, D6.W = $40 and D7.W = $1F, which the
 * handlers save and restore (MOVEM) around their own work. The callers
 * of $00910C read no register a handler leaves.
 *
 * Bytes they set: $FFFC40 and $FFFC41 (the area's scroll locks),
 * $FFFC68 (the first colour), $FFFC72/$FFFC74 (the scroll limits) and
 * $FFFA40 (the stage script's timer).
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    SCRIPT_TIMER = 0xFFFFFA40u, /* word: the stage script's timer */
    LOCK_X = 0xFFFFFC40u,       /* byte */
    LOCK_Y = 0xFFFFFC41u,       /* byte */
    FIRST_COLOUR = 0xFFFFFC68u, /* word: the colour at palette offset 0 */
    LIMIT = 0xFFFFFC72u,        /* word */
    LIMIT_NEXT = 0xFFFFFC74u,   /* word (long at $00A0CA) */
    SCROLL_X = 0xFFFFFC1Au,     /* long */
    SCROLL_Y = 0xFFFFFC1Eu,     /* long */
    SCROLL_X2 = 0xFFFFFC22u,    /* long */
    SCROLL_Y2 = 0xFFFFFC26u,    /* long */
    TILE_CMD = 0x77E00002u,     /* the handlers' tiles: VRAM $37E0 */
    TILE_REGS = 0x94049310u,
};

/* After the DMA queued before is sent, the LZ stream at `src` unpacked
 * and sent to VRAM $37E0 (the code at $009C2C-$009C74 and its copies). */
static void handler_tiles(uint32_t src) {
    sor2_area_wait_dma();
    sor2_area_load_tiles(src, TILE_CMD, TILE_REGS);
}

/* $FFE7B0-$FFEBAF cleared (MOVE.L D1,(A0)+ with D1 = 0, or MOVE.L #0,
 * 256 times): the line scroll table, as many area set-ups do (also the
 * duel's in sor2_duel_area_setups_b.c). */
void sor2_area_clear_line_scroll(void) {
    for (uint32_t i = 0; i < 0x100u; i++) sor2_w32(0xFFFFE7B0u + 4u * i, 0u);
}

static void locks(uint8_t x, uint8_t y) {
    sor2_w8(LOCK_X, x);
    sor2_w8(LOCK_Y, y);
}

/*
 * @routine $009C28
 *
 * The tiles $10E878, $FFFC68 cleared, the sound $0107, the stage title
 * ($00907C), the scroll locks cleared, then the tail.
 */
void sor2_area_setup_009c28(uint8_t d3, uint32_t palette) {
    handler_tiles(0x10E878u);
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_sound_request(0x0107u);
    sor2_stage_title();
    locks(0u, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009B6E
 *
 * The stage script's timer $FFFA40 = $E0 (as $009A0E).
 */
void sor2_area_setup_009b6e(void) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $009C9C
 *
 * $FFFC72 cleared, the sound $0117, the scroll locks cleared, the tail.
 */
void sor2_area_setup_009c9c(uint8_t d3, uint32_t palette) {
    sor2_w16(LIMIT, 0u);
    sor2_sound_request(0x0117u);
    locks(0u, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009AEE
 *
 * $FFE7B0-$FFEBAF cleared, the locks 0 and $FF, the tiles $10ED68, the
 * sound $0107, $FFFC72 cleared, the tail.
 */
void sor2_area_setup_009aee(uint8_t d3, uint32_t palette) {
    sor2_area_clear_line_scroll();
    locks(0u, 0xFFu);
    handler_tiles(0x10ED68u);
    sor2_sound_request(0x0107u);
    sor2_w16(LIMIT, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009DF4
 *
 * The tiles $106AE0, the locks cleared, the sound $010F, the stage
 * title, $FFFC68 cleared, the tail.
 */
void sor2_area_setup_009df4(uint8_t d3, uint32_t palette) {
    handler_tiles(0x106AE0u);
    locks(0u, 0u);
    sor2_sound_request(0x010Fu);
    sor2_stage_title();
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009ED4
 *
 * The tiles $117F98, then the tail ($009F26, the table's next entry, is
 * its jump to the tail alone).
 */
void sor2_area_setup_009ed4(uint8_t d3, uint32_t palette) {
    handler_tiles(0x117F98u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009F26
 *
 * The jump to the tail alone.
 */
void sor2_area_setup_009f26(uint8_t d3, uint32_t palette) {
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009CBE
 *
 * The sound $0116; $FFE7B0-$FFEBAF cleared; 20 longs cleared from `a1`,
 * $00910C's A1 (the original loads A0 = $FFEBB0 but stores through
 * (A1)+); $FFFC72, $FFFC66 and the long $FFFC74 cleared; the locks $FF
 * and $FF; the tiles $100000; the tail. Its areas (the record's third
 * stream, $00970E, is never 0 for them) leave A1 past that stream's
 * output at $FF0000 ($0030C0's end), which sor2_area_setup passes.
 */
void sor2_area_setup_009cbe(uint8_t d3, uint32_t palette, uint32_t a1) {
    sor2_sound_request(0x0116u);
    sor2_area_clear_line_scroll();
    for (uint32_t i = 0; i < 20u; i++) sor2_w32(a1 + 4u * i, 0u);
    sor2_w16(LIMIT, 0u);
    sor2_w16(0xFFFFFC66u, 0u);
    sor2_w32(LIMIT_NEXT, 0u);
    locks(0xFFu, 0xFFu);
    handler_tiles(0x100000u);
    sor2_area_start_tail(d3, palette);
}

/* $FF9800-$FF9FFF: 512 longs of `d2`, $00910C's D2 (the code at $009BF0,
 * $009DD8, $009F46): its low word is $FFFF for these handlers' areas (both
 * planes drawn: $0017D0's DBRA), its upper word what reached $00910C or
 * its frame waits' linked placement ($01101A) left (sor2_area_setup). */
static void fill_9800(uint32_t d2) {
    for (uint32_t i = 0; i < 0x200u; i++) sor2_w32(0xFFFF9800u + 4u * i, d2);
}

/*
 * @routine $009BD4
 *
 * Stage $0A, area 0 (the stage's start): $FFE7B0-$FFEBAF cleared; the
 * locks 0 and $FF; $FF9800 filled with `d2` ($00910C's D2); $FFFC72
 * cleared, $FFFC74 = $FFFF; the sound $010D; the stage title ($00907C);
 * $FFFC68 = $0A22 (after the MOVEM restore); the tail.
 */
void sor2_area_setup_009bd4(uint8_t d3, uint32_t palette, uint32_t d2) {
    sor2_area_clear_line_scroll();
    locks(0u, 0xFFu);
    fill_9800(d2);
    sor2_w16(LIMIT, 0u);
    sor2_w16(LIMIT_NEXT, 0xFFFFu);
    sor2_sound_request(0x010Du);
    sor2_stage_title();
    sor2_w16(FIRST_COLOUR, 0x0A22u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009DAC
 *
 * Stage 8, area 6: $FFE7B0-$FFEBAF cleared; $FFFC72 cleared, $FFFC74 =
 * $FFFF, $FFFC72 cleared again; the locks 0 and $FF; $FF9800 filled with
 * `d2` ($00910C's D2); $FFFC68 = $0200 (after the MOVEM restore); the
 * tail.
 */
void sor2_area_setup_009dac(uint8_t d3, uint32_t palette, uint32_t d2) {
    sor2_area_clear_line_scroll();
    sor2_w16(LIMIT, 0u);
    sor2_w16(LIMIT_NEXT, 0xFFFFu);
    sor2_w16(LIMIT, 0u);
    locks(0u, 0xFFu);
    fill_9800(d2);
    sor2_w16(FIRST_COLOUR, 0x0200u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009F2A
 *
 * Stage 4, area $0C: $FFE7B0-$FFEBAF cleared; the locks 0 and $FF;
 * $FF9800 filled with `d2` ($00910C's D2); $FFFC72 cleared, $FFFC74 =
 * $FFFF; the tiles $1188D0; the sound $0114; the tail.
 */
void sor2_area_setup_009f2a(uint8_t d3, uint32_t palette, uint32_t d2) {
    sor2_area_clear_line_scroll();
    locks(0u, 0xFFu);
    fill_9800(d2);
    sor2_w16(LIMIT, 0u);
    sor2_w16(LIMIT_NEXT, 0xFFFFu);
    handler_tiles(0x1188D0u);
    sor2_sound_request(0x0114u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009E68
 *
 * The tiles $106AE0, the locks cleared, the sound $010F, the tail.
 */
void sor2_area_setup_009e68(uint8_t d3, uint32_t palette) {
    handler_tiles(0x106AE0u);
    locks(0u, 0u);
    sor2_sound_request(0x010Fu);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009FBE
 *
 * $FFFA40 = $E0.
 */
void sor2_area_setup_009fbe(void) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $009FC6
 *
 * The locks cleared, the tiles $106AE0, the sound $0111, the stage
 * title, $FFFC68 cleared, the tail.
 */
void sor2_area_setup_009fc6(uint8_t d3, uint32_t palette) {
    locks(0u, 0u);
    handler_tiles(0x106AE0u);
    sor2_sound_request(0x0111u);
    sor2_stage_title();
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A03A
 *
 * The tiles $100000, $FFE7B0-$FFEBAF cleared, $FFFC72 cleared, the
 * locks 0 and 1, the tail.
 */
void sor2_area_setup_00a03a(uint8_t d3, uint32_t palette) {
    handler_tiles(0x100000u);
    sor2_area_clear_line_scroll();
    sor2_w16(LIMIT, 0u);
    locks(0u, 1u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A0AE
 *
 * $FFFA40 = $E0.
 */
void sor2_area_setup_00a0ae(void) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $00A0B8
 *
 * The sound $0108, the long $FFFC74 = $8000, $FFFC41 cleared, the tail.
 */
void sor2_area_setup_00a0b8(uint8_t d3, uint32_t palette) {
    sor2_sound_request(0x0108u);
    sor2_w32(LIMIT_NEXT, 0x00008000u);
    sor2_w8(LOCK_Y, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A0B6
 *
 * Nothing (an RTS).
 */
void sor2_area_setup_00a0b6(void) {}

/*
 * @routine $00A0DA
 *
 * The sound $0102, then the tail ($00A0EC, its jump to the tail).
 */
void sor2_area_setup_00a0da(uint8_t d3, uint32_t palette) {
    sor2_sound_request(0x0102u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A0EC
 *
 * The jump to the tail alone.
 */
void sor2_area_setup_00a0ec(uint8_t d3, uint32_t palette) {
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009D5A
 *
 * $FFFC72 cleared, the locks cleared, the sound $0106, the stage title,
 * $FFFC68 cleared, the tail.
 */
void sor2_area_setup_009d5a(uint8_t d3, uint32_t palette) {
    sor2_w16(LIMIT, 0u);
    locks(0u, 0u);
    sor2_sound_request(0x0106u);
    sor2_stage_title();
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $009BCC
 *
 * $FFFA40 = $E0.
 */
void sor2_area_setup_009bcc(void) {
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $009BBA
 *
 * The sound $0102, then $FFFA40 = $E0 ($009BCC's code).
 */
void sor2_area_setup_009bba(void) {
    sor2_sound_request(0x0102u);
    sor2_area_setup_009bcc();
}

/*
 * @routine $009D88
 *
 * The locks cleared, the sound $0105, $FFFC68 = $0602, the tail.
 */
void sor2_area_setup_009d88(uint8_t d3, uint32_t palette) {
    locks(0u, 0u);
    sor2_sound_request(0x0105u);
    sor2_w16(FIRST_COLOUR, 0x0602u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $0099FC
 *
 * The sound $0102, then $FFFA40 = $E0 (it falls into $009A0E).
 */
void sor2_area_setup_0099fc(void) {
    sor2_sound_request(0x0102u);
    sor2_w16(SCRIPT_TIMER, 0x00E0u);
}

/*
 * @routine $00A0F0
 *
 * The tiles $1005B8, $FFE7B0-$FFEBAF cleared, $FFFC72 cleared, the
 * locks 0 and 1, the sound $011A, the stage title, $FFFC68 cleared, the
 * tail.
 */
void sor2_area_setup_00a0f0(uint8_t d3, uint32_t palette) {
    handler_tiles(0x1005B8u);
    sor2_area_clear_line_scroll();
    sor2_w16(LIMIT, 0u);
    locks(0u, 1u);
    sor2_sound_request(0x011Au);
    sor2_stage_title();
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A17A
 *
 * The sound $0115, $FFFC68 = $0844, the locks cleared, the scroll Y
 * $FFFC1E = $0600 ($FFFC26 cleared), then the tail from $00A48A.
 */
void sor2_area_setup_00a17a(uint8_t d3, uint32_t palette) {
    sor2_sound_request(0x0115u);
    sor2_w16(FIRST_COLOUR, 0x0844u);
    locks(0u, 0u);
    sor2_w32(SCROLL_Y2, 0u);
    sor2_w32(SCROLL_Y, 0x06000000u);
    sor2_area_start_tail_a48a(d3, palette);
}

/*
 * @routine $009B76
 *
 * The sound $044A; the palette's colour at +$20 written to CRAM 0 (the
 * VDP command $C0000000, then the data port) and to $FFEC00; then the
 * area's palette faded in at level 0 ($0018D0 with $00910C's A6, D6 =
 * $40, D5 = 0 and D7 = $1F, which the original jumps to).
 */
void sor2_area_setup_009b76(uint32_t palette) {
    sor2_sound_request(0x044Au);
    sor2_vdp_ctrl32(0xC0000000u);
    const uint16_t colour = sor2_be16(sor2_data(palette + 0x20u, 2u));
    sor2_vdp_data(colour);
    sor2_w16(0xFFFFEC00u, colour);
    sor2_fade_palette(palette, 0x40u, 0u, 0x1Fu);
}

/*
 * @routine $009BA6
 *
 * The sound $0102.
 */
void sor2_area_setup_009ba6(void) {
    sor2_sound_request(0x0102u);
}

/*
 * @routine $00A1AA
 *
 * The tiles $100B20, the locks cleared, $FFFC68 = $0CA8, the sound
 * $010A, the stage title, the tail.
 */
void sor2_area_setup_00a1aa(uint8_t d3, uint32_t palette) {
    handler_tiles(0x100B20u);
    locks(0u, 0u);
    sor2_w16(FIRST_COLOUR, 0x0CA8u);
    sor2_sound_request(0x010Au);
    sor2_stage_title();
    sor2_area_start_tail(d3, palette);
}

/*
 * @routine $00A220
 *
 * The sound $0448, the scroll positions set ($FFFC26 cleared, $FFFC1E =
 * $0400, $FFFC22 and $FFFC1A = $FFA0), then the tail from $00A492.
 */
void sor2_area_setup_00a220(uint8_t d3, uint32_t palette) {
    sor2_sound_request(0x0448u);
    sor2_w32(SCROLL_Y2, 0u);
    sor2_w32(SCROLL_Y, 0x04000000u);
    sor2_w32(SCROLL_X2, 0xFFA00000u);
    sor2_w32(SCROLL_X, 0xFFA00000u);
    sor2_area_start_tail_a492(d3, palette);
}

/*
 * @routine $00A252
 *
 * The sound $0448.
 */
void sor2_area_setup_00a252(void) {
    sor2_sound_request(0x0448u);
}

/*
 * @routine $00A266
 *
 * Nothing (an RTS).
 */
void sor2_area_setup_00a266(void) {}

/*
 * @routine $00A278
 *
 * The duel's area: the locks cleared, the sound $0112, the display on
 * ($00A268), $FFFC68 cleared, the tail.
 */
void sor2_area_setup_00a278(uint8_t d3, uint32_t palette) {
    locks(0u, 0u);
    sor2_sound_request(0x0112u);
    sor2_vdp_display_on();
    sor2_w16(FIRST_COLOUR, 0u);
    sor2_area_start_tail(d3, palette);
}
