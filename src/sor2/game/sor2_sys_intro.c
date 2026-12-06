/*
 * The attract intro's story screens (game mode $24, main loop $022F34)
 * (M2.2b): pictures drawn from tile maps, objects moved across them, the
 * story's colours and its text, typed a character at a time. The
 * version register ($A10001 bit 7, read through sor2_dev_read) picks the
 * export text (one byte a character) or the Japanese (one word).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    VDP_ROW = 0x00800000u,        /* one plane row (128 bytes) in a VDP command */
    IO_VERSION = 0xA10001u,       /* bit 7: an export console */
    EXPORT = 0x80u,
    PALETTE_BUFFER = 0xFFFFEC00u,
    PALETTE_DIRTY = 0xFFFFFC4Bu,  /* byte: $FF, send the palette buffer */
    STORY_COLOURS = 0x00A5E2u,    /* 15 colour words */
    STORY_PALETTE1 = 0x42u,       /* palette lines 2 and 3, from colour 1 */
    STORY_PALETTE2 = 0x62u,
    STORY_PALETTE = 0x02454Au,    /* a $001808 record */

    /* the objects that cross the pictures: 16.16 X, Y at +$20, +$24, copied to +$02, +$06 */
    OBJ_FLIPPED = 0x0Fu,          /* bit 0: moving left */
    OBJ_FLAGS = 0x1Eu,            /* bit 4 set here */
    OBJ_MOVED = 0x10u,
    OBJ_X = 0x20u,
    OBJ_Y = 0x24u,
    OBJ_X_COPY = 0x02u,
    OBJ_Y_COPY = 0x06u,
    OBJ_SPEED_X = 0x40u,          /* longs, used once and cleared */
    OBJ_SPEED_Y = 0x44u,

    /* the text */
    TEXT_LINE = 0xFFFF9016u,      /* word: the line's first column */
    TEXT_ROWS = 0x20u,
    TILE_BASE = 0xFFFFFC12u,      /* word: added to a character's tile */
    TEXT_TILES = 0xFFFF9032u,     /* word: the text's palette and tile base */
    JAPANESE_WIDTH = 0x28u,       /* bytes of a full line of Japanese text */
    EXPORT_INDENT = 5u,
    TEXT_MAP = 0xFFFF8700u,       /* $10E words cleared to $FFFF */
    TEXT_MAP_WORDS = 0x10Eu,
    TEXT_SLOTS = 0xFFFF891Cu,     /* 25 words cleared to $FFFF */
    TEXT_SLOT_WORDS = 0x19u,
    SCROLL_Y = 0xFFFF9000u,       /* long, 16.16 */
    SCROLL_STEP = 0xFFFF9004u,    /* longs: three speeds */
    SCROLL_STEP2 = 0xFFFF9008u,
    SCROLL_STEP3 = 0xFFFF900Cu,
    SCROLL_SUM = 0xFFFF901Eu,     /* long */
};

/*
 * @routine $022F10
 *
 * Write a tile map of `rows` + 1 rows (D6.W) of `cols` + 1 words (D7.W)
 * from `src` (A6) to the VDP: each row at the write command `cmd` (D5,
 * one plane row further down each time), each word plus `tile_add`
 * (D4.W). Its callers ($022F06, $023204, $023254) restore SR and return,
 * reading no register.
 */
void sor2_story_draw_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows, uint16_t tile_add) {
    do {
        sor2_vdp_ctrl32(cmd);
        uint16_t n = cols;
        do {
            sor2_vdp_data((uint16_t)(sor2_be16(sor2_data(src, 2u)) + tile_add));
            src += 2u;
        } while (n-- != 0u);
        cmd += VDP_ROW;
    } while (rows-- != 0u);
}

/*
 * @routine $0234CE
 *
 * Move one of the intro's objects (`self`, A5): set bit 4 of +$1E, add
 * the X speed +$40 (negated when +$0F bit 0 is set) to the 16.16 X +$20
 * and the Y speed +$44 to Y +$24, clear both speeds and copy X, Y to
 * +$02, +$06. Its caller ($022F6A) reads no register but A5, which it
 * leaves.
 */
void sor2_story_move_object(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS, (uint8_t)(sor2_r8(self + OBJ_FLAGS) | OBJ_MOVED));
    uint32_t dx = sor2_r32(self + OBJ_SPEED_X);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    if ((sor2_r8(self + OBJ_FLIPPED) & 1u) != 0u) dx = 0u - dx;
    sor2_w32(self + OBJ_X, sor2_r32(self + OBJ_X) + dx);
    sor2_w32(self + OBJ_X_COPY, sor2_r32(self + OBJ_X));
    const uint32_t dy = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + dy);
    sor2_w32(self + OBJ_Y_COPY, sor2_r32(self + OBJ_Y));
}

/*
 * @routine $023A48
 *
 * Copy the story's 15 colours at $00A5E2 to `dst` (A0) and set $FFFC4B.
 * Its callers ($023A36, $023A42, the JMP at $024588) read no register.
 */
void sor2_story_copy_colours(uint32_t dst) {
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    for (uint32_t i = 0; i < 15u; i++)
        sor2_w16(dst + 2u * i, sor2_be16(sor2_data(STORY_COLOURS + 2u * i, 2u)));
}

/*
 * @routine $023A2E
 *
 * The story's colours into palette lines 2 and 3 ($FFEC42, $FFEC62).
 * Its callers ($023168, $023A08) read no register.
 */
void sor2_story_colours(void) {
    sor2_story_copy_colours(PALETTE_BUFFER + STORY_PALETTE1);
    sor2_story_copy_colours(PALETTE_BUFFER + STORY_PALETTE2);
}

/*
 * @routine $023A62
 *
 * Reset the text's scroll: $FF9016, $FF901E and $FF9000 cleared, and the
 * three speeds at $FF9004 (16.16): $10, $08, $02 on an export console,
 * $18, $10, $03 on a Japanese one. Its caller ($023A12) reads no
 * register.
 */
void sor2_story_text_reset(void) {
    sor2_w16(TEXT_LINE, 0u);
    sor2_w32(SCROLL_SUM, 0u);
    sor2_w32(SCROLL_Y, 0u);
    const bool overseas = (sor2_dev_read(IO_VERSION, 1u) & EXPORT) != 0u;
    sor2_w32(SCROLL_STEP, overseas ? 0x00100000u : 0x00180000u);
    sor2_w32(SCROLL_STEP2, overseas ? 0x00080000u : 0x00100000u);
    sor2_w32(SCROLL_STEP3, overseas ? 0x00020000u : 0x00030000u);
}

/*
 * @routine $02449A
 *
 * Clear the text's map ($FF8700, $10E words) and slots ($FF891C, 25
 * words) to $FFFF. Its callers ($023156, $0239CC, $023C40, $023D4A) read
 * no register.
 */
void sor2_story_text_clear(void) {
    for (uint32_t i = 0; i < TEXT_MAP_WORDS; i++) sor2_w16(TEXT_MAP + 2u * i, 0xFFFFu);
    for (uint32_t i = 0; i < TEXT_SLOT_WORDS; i++) sor2_w16(TEXT_SLOTS + 2u * i, 0xFFFFu);
}

/*
 * @routine $02453E
 *
 * Load the story's palette record at $02454A ($001808, a JMP there). Its
 * callers ($023130, $0231A0, $023A16, $023CB8) read no register.
 */
void sor2_story_palette(void) { sor2_load_palette(STORY_PALETTE); }

/*
 * @routine $024016
 *
 * The text row `row` (D2.W) below the first line $FF9016, wrapped at 32
 * rows (one subtraction when the sum, signed, is 32 or more). Returns D2,
 * the only register its callers ($02402A, $0240BA, $02410C, $024120,
 * $02413E) read; they read the word alone.
 */
uint16_t sor2_story_text_row(uint16_t row) {
    row = (uint16_t)(row + sor2_r16(TEXT_LINE));
    if ((int16_t)row >= (int16_t)TEXT_ROWS) row = (uint16_t)(row - TEXT_ROWS);
    return row;
}

/*
 * @routine $024456
 *
 * Put one character tile: (`c` & $FF) + $FFFC12 + $FF9032 written at
 * the VRAM address `vram` (D1.W) through a write command. Its callers
 * ($024090, $0242B0) read none of D0, D1, D3 or D4 afterwards.
 */
void sor2_story_put_char(uint16_t c, uint16_t vram) {
    const uint16_t tile = (uint16_t)((c & 0xFFu) + sor2_r16(TILE_BASE) + sor2_r16(TEXT_TILES));
    const uint32_t cmd = ((uint32_t)(vram & 0x3FFFu) + 0x4000u) << 16 | (uint32_t)(vram >> 14);
    sor2_vdp_ctrl32(cmd);
    sor2_vdp_data(tile);
}

/*
 * @inside $02422A
 *
 * $02426C: the length in bytes of the zero-terminated word string at
 * `str`, its zero word left out. Only $02422A calls it, on a Japanese
 * console.
 */
static uint32_t word_string_bytes(uint32_t str) {
    uint32_t end = str;
    while (sor2_be16(sor2_data(end, 2u)) != 0u) end += 2u;
    return end - str;
}

/*
 * @routine $02422A
 *
 * The indent of the text line `str` (A0): 5 columns on an export
 * console; on a Japanese one, half the bytes the line falls short of
 * $28 ($02426C), rounded up to even, and 0 when it does not. Returns D0,
 * which its callers ($024046, $0240D0) read as a byte or a word.
 */
uint16_t sor2_story_text_indent(uint32_t str) {
    if ((sor2_dev_read(IO_VERSION, 1u) & EXPORT) != 0u) return EXPORT_INDENT;
    uint16_t d = (uint16_t)(word_string_bytes(str) - JAPANESE_WIDTH);
    if ((int16_t)d > 0) return 0u;
    d = (uint16_t)((uint16_t)(0u - d) >> 1);
    if ((d & 1u) != 0u) d = (uint16_t)(d + 1u);
    return d;
}
