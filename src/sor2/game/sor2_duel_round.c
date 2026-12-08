/*
 * The duel (M2.2c): the round marks, the health bars, the wall check and
 * the winner's letters, called from the duel's frame ($01010E).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    FONT_BASE = 0xFFFFFC12u,  /* word: the HUD's tile base */
    P1_WINS = 0xFFFFEF56u,    /* word: rounds player 1 has won */
    P2_WINS = 0xFFFFF056u,    /* word */
    TILE_MARK = 0x3Au,        /* + base: a won round's mark */
    STAGE = 0xFFFFFC44u,      /* word */
    WALL_STAGE = 0x0Cu,
    WALL_PLAYER1 = 0xFFFFEF00u,
    WALL_ITEM0 = 0xFFFFF700u,
    WALL_ITEMS = 6u,
    OBJ_STATE = 0x00u,        /* word */
    OBJ_LIFE = 0x80u,         /* word: the health */
    OBJ_SHOWN = 0xA8u,        /* word: the health shown */
    STATE_LIMIT = 0x36u,
    BAR_TILES = 0x87D187DAu,  /* $001D3E's full cell and end cap (the caller's D3) */
    LETTERS_BUSY = 0xFFFFFC54u, /* byte: bit 0, a graphics DMA is queued */
    LETTERS_SHOWN = 0xFFFFFC3Fu, /* byte */
    LETTERS_LZ = 0x0341E0u,   /* the letters' tiles, an LZ stream */
    LETTERS_BUF = 0xFFFFA900u,
    DMA_CMD = 0xFFFFFC56u,    /* long: the VRAM write command */
    DMA_LEN = 0xFFFFFC5Au,    /* long: the DMA length registers */
    DMA_ATTR = 0xFFFFFC5Eu,   /* word: the sprites' attributes */
    LETTER_TABLE = 0xFFFFFCA0u, /* long: three words a letter (animation, X, Y) */
    LETTERS = 0xFFFFFA60u,    /* thirteen objects of $20 bytes */
    LETTER_COUNT = 13u,
    STEPS = 0xFFFFFC3Au,      /* word: frames of the letters' move */
};

/*
 * @routine $0105DE
 *
 * Draw the rounds won: player 1's $FFEF56 (one: a mark at $519E0003;
 * two or more: also at $519C0003, first) and player 2's $FFF056 ($51C8,
 * $51C6), each mark the tile $3A + the base at $FFFC12. Its callers
 * ($00A504, $010582) read no register it leaves.
 */
void sor2_duel_marks(void) {
    const uint16_t p1 = sor2_r16(P1_WINS);
    if (p1 != 0u) {
        if (p1 != 1u) {
            sor2_vdp_ctrl32(0x519C0003u);
            sor2_vdp_data((uint16_t)(TILE_MARK + sor2_r16(FONT_BASE)));
        }
        sor2_vdp_ctrl32(0x519E0003u);
        sor2_vdp_data((uint16_t)(TILE_MARK + sor2_r16(FONT_BASE)));
    }
    const uint16_t p2 = sor2_r16(P2_WINS);
    if (p2 != 0u) {
        if (p2 != 1u) {
            sor2_vdp_ctrl32(0x51C60003u);
            sor2_vdp_data((uint16_t)(TILE_MARK + sor2_r16(FONT_BASE)));
        }
        sor2_vdp_ctrl32(0x51C80003u);
        sor2_vdp_data((uint16_t)(TILE_MARK + sor2_r16(FONT_BASE)));
    }
}

/*
 * @routine $0101FA
 *
 * On stage $0C ($FFFC44) the wall check $01022A (sor2_duel_wall_push)
 * for both players ($FFEF00, $FFF000) and the six item objects at
 * $FFF700 ($80 bytes each). On any other stage nothing. Its caller
 * ($01012E) reads no register it leaves.
 */
void sor2_duel_walls(void) {
    if (sor2_r16(STAGE) != WALL_STAGE) return;
    sor2_duel_wall_push(WALL_PLAYER1);
    sor2_duel_wall_push(WALL_PLAYER1 + 0x100u);
    for (uint32_t i = 0; i < WALL_ITEMS; i++) sor2_duel_wall_push(WALL_ITEM0 + 0x80u * i);
}

/*
 * @routine $0104B4
 *
 * A duel player's health bar: for `self` (A2) in a state below $36, the
 * health shown +$A8 steps toward the health +$80 (-1 when +$80 is below
 * it, signed; +2 when above) and the bar is redrawn ($001D3E, jumped to,
 * with the tiles $87D1 and $87DA). Its callers ($01014C, $01016A) read no
 * register it leaves.
 */
void sor2_duel_bar(uint32_t self) {
    if (sor2_r16(self + OBJ_STATE) >= STATE_LIMIT) return;
    const int16_t life = (int16_t)sor2_r16(self + OBJ_LIFE);
    const int16_t shown = (int16_t)sor2_r16(self + OBJ_SHOWN);
    if (life == shown) return;
    sor2_w16(self + OBJ_SHOWN, (uint16_t)(life < shown ? shown - 1 : shown + 2));
    sor2_draw_bar(self, BAR_TILES);
}

/* ASR.L #3 of a 16.16 distance, at least 1.0 when it gives 0. */
static uint32_t step_of(uint32_t d) {
    const uint32_t s = (uint32_t)((int32_t)d >> 3);
    return s == 0u ? 0x00010000u : s;
}

/*
 * @routine $0102CA
 *
 * The winner's letters: $FFFC3F set; frames ($001A18) until bit 0 of
 * $FFFC54 is clear; the letters' tiles ($0341E0, unpacked to $FFA900 by
 * $0030C0) queued for the VBlank DMA ($FFFC56 = $43200002, $FFFC5A =
 * $940F9300, $FFFC54 bit 0 set); the thirteen objects at $FFFA60 started
 * from the table at the long $FFFCA0 (animation, X, Y words each), with
 * attributes $FFFC5E ^ $8000 | $0419, kind $9E, +$10 = $FFFF, +$1E =
 * $10. Then $1E frames, each after a frame wait, every letter moving an
 * eighth of the way (ASR, at least 1.0) to Y $50 and X $38 + $10 * n
 * (16.16 longs at +$06 and +$02); at the end they are put there. It
 * leaves D2 = $01080108 (the X long $380000 after thirteen steps of
 * $100000, then the X word $38 after thirteen of $10), which it returns:
 * the round's end leaves its upper word to the next set-up ($00910C).
 * Its callers ($0102AE, $0102C2, $01057E) read no other register it
 * leaves.
 */
uint32_t sor2_duel_win_letters(void) {
    sor2_w8(LETTERS_SHOWN, 0xFFu);
    do {
        sor2_wait_frames(0u);
    } while ((sor2_r8(LETTERS_BUSY) & 1u) != 0u);
    (void)sor2_decompress(LETTERS_LZ, LETTERS_BUF);
    sor2_w32(DMA_CMD, 0x43200002u);
    sor2_w32(DMA_LEN, 0x940F9300u);
    sor2_w8(LETTERS_BUSY, (uint8_t)(sor2_r8(LETTERS_BUSY) | 1u));
    uint32_t obj = LETTERS;
    uint32_t src = sor2_r32(LETTER_TABLE);
    for (unsigned n = 0; n < LETTER_COUNT; n++, obj += 0x20u, src += 6u) {
        const uint8_t *rec = sor2_data(src, 6u);
        sor2_w16(obj + 0x0Au, (uint16_t)((sor2_r16(DMA_ATTR) ^ 0x8000u) | 0x0419u));
        sor2_w16(obj + 0x0Cu, 0x009Eu);
        sor2_w16(obj + 0x0Eu, sor2_be16(rec));
        sor2_w16(obj + 0x10u, 0xFFFFu);
        sor2_w16(obj + 0x02u, sor2_be16(rec + 2));
        sor2_w16(obj + 0x06u, sor2_be16(rec + 4));
        sor2_w8(obj + 0x1Eu, 0x10u);
    }
    sor2_w16(STEPS, 0x1Eu);
    do {
        sor2_wait_frames(0u);
        obj = LETTERS;
        uint32_t x = 0x00380000u;
        for (unsigned n = 0; n < LETTER_COUNT; n++, obj += 0x20u, x += 0x00100000u) {
            sor2_w32(obj + 0x06u, sor2_r32(obj + 0x06u) + step_of(0x00500000u - sor2_r32(obj + 0x06u)));
            sor2_w32(obj + 0x02u, sor2_r32(obj + 0x02u) + step_of(x - sor2_r32(obj + 0x02u)));
        }
        sor2_w16(STEPS, (uint16_t)(sor2_r16(STEPS) - 1u));
    } while (sor2_r16(STEPS) != 0u);
    obj = LETTERS;
    uint16_t x = 0x38u;
    for (unsigned n = 0; n < LETTER_COUNT; n++, obj += 0x20u, x = (uint16_t)(x + 0x10u)) {
        sor2_w16(obj + 0x06u, 0x50u);
        sor2_w16(obj + 0x02u, x);
    }
    return 0x01080108u;
}
