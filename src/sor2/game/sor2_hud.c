/*
 * The players' HUD: score, lives and health bar, drawn through the VDP
 * ports (M2.2b). Writes go through sor2_vdp_* in the original's order and
 * sizes.
 */
#include "sor2_game.h"

enum {
    FONT_BASE = 0xFFFFFC12u, /* word: the HUD's tile base (bits 12-15: palette) */
    OBJ_SCORE = 0x96u,       /* three BCD bytes, most significant first */
    OBJ_SCORE_DIRTY = 0x99u, /* nonzero: the score is to be redrawn */
    OBJ_HUD_CMD = 0x74u,     /* long: VDP write command of the player's HUD */
    TILE_BLANK = 0x3Bu,      /* a leading zero's tile */
    TILE_DIGIT0 = 0x30u,
    TILE_TALL0 = 0x5Cu,      /* the tall digits' first tiles, two a digit */
    OBJ_NAME = 0x78u,        /* the player's name, up to eight bytes */
    PANEL_NAME_LEN = 8u,
    OBJ_LIVES = 0x82u,       /* word */
    OBJ_FACE = 0x84u,        /* word: the face's first tile */
    OBJ_BAR_CELLS = 0x90u,   /* word: the bar's cells - 1 */
    BAR_MAX_CELLS = 12u,
    OBJ_HEALTH = 0xA8u,      /* word: eight a cell */
    OBJ_NEXT_LIFE = 0xB0u,   /* three BCD bytes, then the mark table offset */
    PALETTE_BITS = 0xF000u,
    TILE_BAR_EMPTY = 0x70u,  /* + base: a cell with no health */
    TILE_BAR_NONE = 0x0780u, /* past the bar */
    STAGE_TIMER = 0xFFFFFC3Cu,  /* BCD byte */
    NO_EXTRA_LIVES = 0xFFFFFCFEu, /* nonzero: no extra lives */
    EXTRA_LIFE_MARKS = 0x00A572u, /* longs: score mark and next offset */
    SOUND_EXTRA_LIFE = 0x0428u,
};

/*
 * @routine $001B3C
 *
 * Redraw the score of the player `self` (A2) when +$99 is set: clear it,
 * set the VDP address +$74 + $000C0000, and write the six BCD digits at
 * +$96 as tiles (digit + $30, + the base at $FFFC12), leading zeros as
 * blank tiles ($3B + base) but the last digit always drawn. Its callers
 * ($008A18, $00B518 and others) read no register or flag it leaves.
 */
void sor2_draw_score(uint32_t self) {
    if (sor2_r8(self + OBJ_SCORE_DIRTY) == 0u) return;
    sor2_w8(self + OBJ_SCORE_DIRTY, 0u);
    sor2_vdp_ctrl32(sor2_r32(self + OBJ_HUD_CMD) + 0x000C0000u);
    bool leading = true;
    for (unsigned i = 0; i < 6u; i++) {
        const uint8_t b = sor2_r8(self + OBJ_SCORE + i / 2u);
        const uint8_t digit = (i & 1u) == 0u ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
        if (digit != 0u || i == 5u) leading = false;
        const uint16_t tile = leading ? TILE_BLANK : (uint16_t)(digit + TILE_DIGIT0);
        sor2_vdp_data((uint16_t)(tile + sor2_r16(FONT_BASE)));
    }
}

/*
 * @routine $001AFC
 *
 * Write the zero-terminated string at `str` (A0) to the VDP port `port`
 * (A1; $C00000 at every call site): each byte plus the tile base at
 * $FFFC12 as one word. Its callers ($00B7BE, $00FD18 and others, and the
 * routines that end with a JMP here) read only A1 afterwards, which it
 * does not change; the end of the string it leaves in A0 is not returned.
 */
void sor2_draw_text(uint32_t str, uint32_t port) {
    for (;;) {
        const uint8_t c = *sor2_data(str++, 1u);
        if (c == 0u) return;
        sor2_dev_write(port, (uint16_t)(c + sor2_r16(FONT_BASE)), 2u);
    }
}

/*
 * @routine $001B0C
 *
 * Draw one tall digit (two tiles, one above the other): the VDP's
 * auto-increment set to $80 (a row), the write command `cmd` (D1), the
 * tiles $5C + 2 * (digit & $F) and the one after, plus the base at
 * $FFFC12, then the auto-increment set back to 2. Its callers ($001CA6,
 * $001CC4) read none of the registers it leaves.
 */
void sor2_draw_tall_digit(uint16_t digit, uint32_t cmd) {
    sor2_vdp_ctrl(0x8F80u);
    sor2_vdp_ctrl32(cmd);
    const uint16_t tile = (uint16_t)((uint16_t)((digit & 0x0Fu) << 1) + TILE_TALL0 + sor2_r16(FONT_BASE));
    sor2_vdp_data(tile);
    sor2_vdp_data((uint16_t)(tile + 1u));
    sor2_vdp_ctrl(0x8F02u);
}

/*
 * @routine $001CE8
 *
 * Draw the HUD panel of the player `self` (A2) at its VDP command +$74:
 * the name (up to eight bytes at +$78, to a zero byte) as tiles plus the
 * base at $FFFC12; the 2x2 face tiles from +$84 (with the base's palette
 * bits 12-15) at +$74 - $00060000 and the row below; then at
 * +$74 + $007E0000 the health bar: +$90 + 1 cells for the health +$A8,
 * eight a cell (full: `tiles`' high word; the cell where it ends: that
 * plus (health >> 1) & 3 when that is not 0; after it: base + $70), the
 * end cap (`tiles`' low word), both with the palette bits, and 12 - +$90
 * + 1 cells of $0780 when +$90 is not 12. `tiles` is the caller's D3
 * ($87D187D9 from $001CC4). The counts are the original's DBF loops on
 * words. Its callers ($001E6A, $008094, $00B6FE) read none of the
 * registers it leaves.
 */
void sor2_draw_panel(uint32_t self, uint32_t tiles) {
    sor2_vdp_ctrl32(sor2_r32(self + OBJ_HUD_CMD));
    for (unsigned i = 0; i < PANEL_NAME_LEN; i++) {
        const uint8_t c = sor2_r8(self + OBJ_NAME + i);
        if (c == 0u) break;
        sor2_vdp_data((uint16_t)(c + sor2_r16(FONT_BASE)));
    }
    uint16_t face = (uint16_t)(sor2_r16(self + OBJ_FACE) | (sor2_r16(FONT_BASE) & PALETTE_BITS));
    const uint32_t face_cmd = sor2_r32(self + OBJ_HUD_CMD) - 0x00060000u;
    sor2_vdp_ctrl32(face_cmd);
    sor2_vdp_data(face++);
    sor2_vdp_data(face++);
    sor2_vdp_ctrl32(face_cmd + 0x00800000u);
    sor2_vdp_data(face++);
    sor2_vdp_data(face);
    sor2_draw_bar(self, tiles);
}

/*
 * The health bar of `self` (A2), the code at $001D3E that $001CE8 falls
 * into and $0077D4 jumps to (not an entry of its own): at +$74 +
 * $007E0000, +$90 + 1 cells for the health +$A8 as $001CE8 describes,
 * the end cap, and the cells of $0780 past the bar.
 */
void sor2_draw_bar(uint32_t self, uint32_t tiles) {
    const uint16_t palette = (uint16_t)(sor2_r16(FONT_BASE) & PALETTE_BITS);
    const uint16_t full = (uint16_t)((uint16_t)(tiles >> 16) | palette);
    const uint16_t cap = (uint16_t)((uint16_t)tiles | palette);
    sor2_vdp_ctrl32(sor2_r32(self + OBJ_HUD_CMD) + 0x007E0000u);
    uint16_t health = sor2_r16(self + OBJ_HEALTH);
    /* The partial cell's step (the original's D4.B): -1 when none is left. */
    int part = (health & 0x8000u) != 0u ? -1 : (int)((health >> 1) & 3u);
    uint16_t tile = full;
    uint16_t n = sor2_r16(self + OBJ_BAR_CELLS);
    do {
        health = (uint16_t)(health - 8u);
        if ((health & 0x8000u) != 0u) {
            if (part <= 0) {
                tile = (uint16_t)(sor2_r16(FONT_BASE) + TILE_BAR_EMPTY);
            } else {
                tile = (uint16_t)(tile + (uint16_t)part);
                part = -1;
            }
        }
        sor2_vdp_data(tile);
    } while (n-- != 0u);
    sor2_vdp_data(cap);
    n = (uint16_t)(BAR_MAX_CELLS - sor2_r16(self + OBJ_BAR_CELLS));
    if (n == 0u) return;
    do {
        sor2_vdp_data(TILE_BAR_NONE);
    } while (n-- != 0u);
}

/*
 * @routine $001CC4
 *
 * Draw the lives of the player `self` (A2): the digit +$82 + 1 (at most
 * 9, an unsigned compare) as a tall digit ($001B0C) at +$74 + $001A0000,
 * then its panel ($001CE8, which the original falls into) with the bar
 * tiles $87D1 (full) and $87D9 (end cap). Its callers ($008A0E, $001BEA
 * and others) read none of the registers it leaves.
 */
void sor2_draw_lives(uint32_t self) {
    uint16_t lives = (uint16_t)(sor2_r16(self + OBJ_LIVES) + 1u);
    if (lives > 9u) lives = 9u;
    sor2_draw_tall_digit(lives, sor2_r32(self + OBJ_HUD_CMD) + 0x001A0000u);
    sor2_draw_panel(self, 0x87D187D9u);
}

/*
 * @routine $001CA6
 *
 * Draw the stage timer, the BCD byte at $FFFC3C, as two tall digits
 * ($001B0C; the original jumps into it for the second) at VDP commands
 * $51260003 and $51280003. Its callers ($0089FC, $00BC8A and others) read
 * none of the registers it leaves.
 */
void sor2_draw_timer(void) {
    const uint8_t t = sor2_r8(STAGE_TIMER);
    sor2_draw_tall_digit((uint16_t)(t >> 4), 0x51260003u);
    sor2_draw_tall_digit(sor2_r8(STAGE_TIMER), 0x51280003u);
}

/* The 68000's ABCD on one byte: dst + src + *x in BCD; *x becomes the
 * decimal carry (digits above 9 give what the 68000 gives). The stage
 * frame's continue tally and the end-of-stage bonus use it too. */
uint8_t sor2_bcd_add(uint8_t dst, uint8_t src, unsigned *x) {
    const unsigned lo = (unsigned)(dst & 0x0Fu) + (src & 0x0Fu) + *x;
    unsigned res = (unsigned)(dst & 0xF0u) + (src & 0xF0u) + lo;
    if (lo > 9u) res += 6u;
    *x = res > 0x99u ? 1u : 0u;
    if (*x != 0u) res += 0x60u;
    return (uint8_t)res;
}

/*
 * @routine $001BB8
 *
 * Add the three BCD bytes that end at `points` (A1; the last byte at
 * points - 1) to the score of the player `self` (A2) at +$96, and set
 * +$99 (redraw). On a carry out of the six digits the score becomes
 * 999999. Otherwise, unless $FFFCFE is set, each time the
 * score reaches the next extra-life mark at +$B0 (three BCD bytes) while
 * +$B3 & $FC is not zero, the mark (+$B0, a long) is reloaded from the
 * table at $00A572 at that offset and the lives +$82 go up by one. After
 * any extra life it redraws the lives and panel ($001CC4) and requests
 * sound $0428. It saves and restores D1-D4, A6 and SR; its callers
 * ($008C2E and others) read none of A0, A1 or D0, which it changes.
 */
void sor2_add_score(uint32_t self, uint32_t points) {
    sor2_w8(self + OBJ_SCORE_DIRTY, 0xFFu);
    unsigned x = 0u;
    for (unsigned i = 3u; i-- > 0u;) {
        points--;
        const uint8_t src = *sor2_data(points, 1u);
        sor2_w8(self + OBJ_SCORE + i, sor2_bcd_add(sor2_r8(self + OBJ_SCORE + i), src, &x));
    }
    bool extra = false;
    if (x != 0u) {
        for (unsigned i = 0; i < 3u; i++) sor2_w8(self + OBJ_SCORE + i, 0x99u);
    } else {
        while (sor2_r8(NO_EXTRA_LIVES) == 0u) {
            unsigned i = 0;
            while (i < 3u && sor2_r8(self + OBJ_SCORE + i) == sor2_r8(self + OBJ_NEXT_LIFE + i)) i++;
            if (i < 3u && sor2_r8(self + OBJ_SCORE + i) < sor2_r8(self + OBJ_NEXT_LIFE + i)) break;
            const uint16_t at = (uint16_t)(sor2_r8(self + OBJ_NEXT_LIFE + 3u) & 0xFCu);
            if (at == 0u) break;
            sor2_w32(self + OBJ_NEXT_LIFE, sor2_be32(sor2_data(EXTRA_LIFE_MARKS + at, 4u)));
            extra = true;
            sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) + 1u));
        }
    }
    if (extra) {
        sor2_draw_lives(self);
        sor2_sound_request(SOUND_EXTRA_LIFE);
    }
}
