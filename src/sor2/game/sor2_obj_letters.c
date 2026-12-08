/*
 * The flying letters of the stage and area titles (M2.2b): thirteen
 * effect objects at $FFFA60 that glide from their table positions to a
 * row, or from the row to their table positions.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    LETTERS = 0xFFFFFA60u,      /* thirteen effect objects, $20 bytes each */
    LETTER_SIZE = 0x20u,
    LETTER_COUNT = 13u,
    LET_STATE = 0x00u,          /* word */
    LET_X = 0x02u,              /* long, 16.16 */
    LET_Y = 0x06u,              /* long, 16.16 */
    LET_TILE = 0x0Au,           /* word */
    LET_KIND = 0x0Cu,           /* word */
    LET_ANIM = 0x0Eu,           /* word: the letter */
    LET_10 = 0x10u,             /* word */
    LET_1E = 0x1Eu,             /* byte */
    DMA_PENDING = 0xFFFFFC54u,  /* byte: bit 0, a VRAM transfer queued */
    DMA_CMD = 0xFFFFFC56u,      /* long: its VDP command */
    DMA_REGS = 0xFFFFFC5Au,     /* long: its length registers */
    TILE_BASE = 0xFFFFFC5Eu,    /* word */
    LETTER_TABLE = 0xFFFFFCA0u, /* long: the letters' table, three words each */
    MOVE_FRAMES = 0xFFFFFC3Au,  /* word */
    TITLE_DONE = 0xFFFFFC3Fu,   /* byte */
    STAGE = 0xFFFFFC42u,        /* word */
    VDP_REG_01 = 0xFFFFFDF6u,   /* word: the VDP's mode register 2 command */
    LETTER_TILES = 0x0341E0u,   /* LZ stream of the letters' tiles */
    TILE_BUFFER = 0xFFFFA900u,
    LETTER_PALETTE = 0x00A5E0u, /* sixteen colours */
    TITLE_TABLE = 0x008FE0u,    /* the title letters: anim, X, Y words */
    ROW_X = 0x00380000u,        /* the row's first letter X, 16.16 */
    ROW_STEP = 0x00100000u,
    ROW_Y = 0x00500000u,
};

/* One eighth of the way from `at` to `to` (16.16, the original's ASR.L
 * #3), at least $10000 when that is 0. */
static uint32_t glide(uint32_t at, uint32_t to) {
    int32_t d = (int32_t)(to - at) >> 3;
    if (d == 0) d = 0x10000;
    return (uint32_t)((int32_t)at + d);
}

/*
 * @routine $008D9A
 *
 * Put up the title letters from the table at the long $FFFCA0 (anim, X,
 * Y words a letter; $00897E passes $00902E, $00907C $008FE0): wait for
 * frames ($001A18 with 0) until bit 0 of $FFFC54 is clear, unpack their
 * tiles ($0341E0 to $FFA900, $0030C0), wait a frame, queue the transfer
 * ($FFFC56 = $7EC00001, $FFFC5A = $940F9300, bit 0 of $FFFC54 set), wait
 * a frame, load the sixteen colours at $00A5E0 at palette offset $20
 * ($0018D0). Then the thirteen letters at $FFFA60: tile ($FFFC5E ^
 * $8000) | $23F6, kind $9E, the table's anim, +$10 = $FFFF, the table's
 * X and Y (high words), +$1E = $10, state 2; the seventh's anim is stage
 * $FFFC42 + $22. For 30 frames each glides an eighth of the way to its
 * place in a row (X $38 + $10 * i, Y $50), then it is put there. It
 * leaves D2 = $01080108 (the row's X long after thirteen steps of
 * $100000 from $380000, then the X word after thirteen of $10 from $38),
 * which it returns: the stage clear ($0089D2) leaves its upper word to
 * the next area's set-up. Its callers read no other register it leaves.
 */
uint32_t sor2_title_letters_in(void) {
    do {
        sor2_wait_frames(0u);
    } while ((sor2_r8(DMA_PENDING) & 0x01u) != 0u);
    (void)sor2_decompress(LETTER_TILES, TILE_BUFFER);
    sor2_wait_frames(0u);
    sor2_w32(DMA_CMD, 0x7EC00001u);
    sor2_w32(DMA_REGS, 0x940F9300u);
    sor2_w8(DMA_PENDING, (uint8_t)(sor2_r8(DMA_PENDING) | 0x01u));
    sor2_wait_frames(0u);
    sor2_fade_palette(LETTER_PALETTE, 0x20u, 0u, 0x0Fu);
    uint32_t t = sor2_r32(LETTER_TABLE);
    for (unsigned i = 0; i < LETTER_COUNT; i++) {
        const uint32_t o = LETTERS + i * LETTER_SIZE;
        sor2_w16(o + LET_TILE, (uint16_t)((sor2_r16(TILE_BASE) ^ 0x8000u) | 0x23F6u));
        sor2_w16(o + LET_KIND, 0x009Eu);
        sor2_w16(o + LET_ANIM, sor2_be16(sor2_data(t, 2u)));
        sor2_w16(o + LET_10, 0xFFFFu);
        sor2_w16(o + LET_X, sor2_be16(sor2_data(t + 2u, 2u)));
        sor2_w16(o + LET_Y, sor2_be16(sor2_data(t + 4u, 2u)));
        sor2_w8(o + LET_1E, 0x10u);
        sor2_w16(o + LET_STATE, 2u);
        t += 6u;
    }
    sor2_w16(LETTERS + 6u * LETTER_SIZE + LET_ANIM, (uint16_t)(sor2_r16(STAGE) + 0x22u));
    sor2_w16(MOVE_FRAMES, 0x1Eu);
    do {
        sor2_wait_frames(0u);
        uint32_t x = ROW_X;
        for (unsigned i = 0; i < LETTER_COUNT; i++) {
            const uint32_t o = LETTERS + i * LETTER_SIZE;
            sor2_w32(o + LET_Y, glide(sor2_r32(o + LET_Y), ROW_Y));
            sor2_w32(o + LET_X, glide(sor2_r32(o + LET_X), x));
            x += ROW_STEP;
        }
        sor2_w16(MOVE_FRAMES, (uint16_t)(sor2_r16(MOVE_FRAMES) - 1u));
    } while (sor2_r16(MOVE_FRAMES) != 0u);
    uint16_t x = (uint16_t)(ROW_X >> 16);
    for (unsigned i = 0; i < LETTER_COUNT; i++) {
        const uint32_t o = LETTERS + i * LETTER_SIZE;
        sor2_w16(o + LET_Y, (uint16_t)(ROW_Y >> 16));
        sor2_w16(o + LET_X, x);
        x = (uint16_t)(x + 0x10u);
    }
    return 0x01080108u;
}

/*
 * @routine $00907C
 *
 * The stage title: the display turned on (bit 6 of $FFFDF7 set, the word
 * $FFFDF6 written to the VDP control port), $FFFC3F cleared, the letters
 * of TITLE_TABLE put up ($008D9A), 60 frames ($001A18 with $3B), then for
 * 30 frames each letter glides an eighth of the way back to its table
 * position (X and Y words, high words of +$02 and +$06), and $FFFC3F is
 * set. Its callers ($0099E0 and the stage script commands from $009C16
 * on) read no register it leaves.
 */
void sor2_stage_title(void) {
    sor2_w8(VDP_REG_01 + 1u, (uint8_t)(sor2_r8(VDP_REG_01 + 1u) | 0x40u));
    sor2_vdp_ctrl(sor2_r16(VDP_REG_01));
    sor2_w8(TITLE_DONE, 0u);
    sor2_w32(LETTER_TABLE, TITLE_TABLE);
    (void)sor2_title_letters_in();
    sor2_wait_frames(0x3Bu);
    sor2_w16(MOVE_FRAMES, 0x1Eu);
    do {
        sor2_wait_frames(0u);
        uint32_t t = TITLE_TABLE;
        for (unsigned i = 0; i < LETTER_COUNT; i++) {
            const uint32_t o = LETTERS + i * LETTER_SIZE;
            const uint32_t y = (uint32_t)sor2_be16(sor2_data(t + 4u, 2u)) << 16;
            sor2_w32(o + LET_Y, glide(sor2_r32(o + LET_Y), y));
            const uint32_t x = (uint32_t)sor2_be16(sor2_data(t + 2u, 2u)) << 16;
            sor2_w32(o + LET_X, glide(sor2_r32(o + LET_X), x));
            t += 6u;
        }
        sor2_w16(MOVE_FRAMES, (uint16_t)(sor2_r16(MOVE_FRAMES) - 1u));
    } while (sor2_r16(MOVE_FRAMES) != 0u);
    sor2_w8(TITLE_DONE, 0xFFu);
}
