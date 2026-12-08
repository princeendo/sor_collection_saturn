/*
 * The stage-clear bonus tally's helpers (M2.2b): three-byte BCD counts
 * drawn as six digits through the VDP data port, and one count's step
 * down by 100 points. Port writes go through sor2_dev_write in the
 * original's order and sizes.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    PAD_PRESSED_1 = 0xFFFFFC09u, /* byte: player 1's newly pressed buttons */
    PAD_PRESSED_2 = 0xFFFFFC0Bu, /* byte: player 2's */
    SOUND_OFF = 0xFFFFFC11u,     /* byte: bit 0 set, the tick sound is played */
    FONT_BASE = 0xFFFFFC12u,     /* word: the tile base */
    STEP_BCD = 0x008ED2u,        /* three BCD bytes, 00 01 00: 100 points */
    VDP_DATA = 0xC00000u,
    TILE_BLANK = 0x20u,          /* a leading zero */
    TILE_DIGIT0 = 0x30u,
    SOUND_TICK = 0x0445u,
};

static void put_tile(uint32_t port, uint16_t tile) {
    sor2_dev_write(port, (uint16_t)(tile + sor2_r16(FONT_BASE)), 2u);
}

/*
 * @routine $008F36
 *
 * Write the three BCD bytes at `bcd` (A0) as six digit tiles ($30 +
 * digit, plus the tile base at $FFFC12) to the port `port` (A1): leading
 * zeros as blank tiles ($20 + base) until the first nonzero digit, but
 * the last digit always drawn. Its callers ($0064FE, and $008F2C's) go on
 * writing through A1, which it does not change, and read nothing else it
 * leaves (A0 three bytes on, D0, D1).
 */
void sor2_draw_bcd6(uint32_t bcd, uint32_t port) {
    bool leading = true;
    for (unsigned i = 0; i < 6u; i++) {
        const uint8_t b = sor2_r8(bcd + i / 2u);
        const uint8_t digit = (i & 1u) == 0u ? (uint8_t)(b >> 4) : (uint8_t)(b & 0x0Fu);
        if (digit != 0u || i == 5u) leading = false;
        put_tile(port, leading ? TILE_BLANK : (uint16_t)(digit + TILE_DIGIT0));
    }
}

/*
 * @routine $008F2C
 *
 * Set the VDP write command `cmd` (D1) and draw the three BCD bytes at
 * `bcd` (A0) there ($008F36, which the original falls into, with A1 =
 * $C00000). Its callers ($007914, $008B7C and others in $00897E) write
 * on through A1 = $C00000, which they can take as the VDP data port; they
 * read nothing else it leaves.
 */
void sor2_draw_bcd6_at(uint32_t bcd, uint32_t cmd) {
    sor2_dev_write(VDP_DATA + 4u, cmd, 4u);
    sor2_draw_bcd6(bcd, VDP_DATA);
}

/* The 68000's SBCD on one byte: dst - src - *x in BCD; *x becomes the
 * decimal borrow (digits above 9 give what the 68000 gives). The stage's,
 * the demo's and the duel's frames' timer steps use it too. */
uint8_t sor2_bcd_sub(uint8_t dst, uint8_t src, unsigned *x) {
    const int lo = (int)(dst & 0x0Fu) - (int)(src & 0x0Fu) - (int)*x;
    int res = (int)(dst & 0xF0u) - (int)(src & 0xF0u) + lo;
    if (lo < 0) res -= 6;
    *x = res < 0 ? 1u : 0u;
    if (*x != 0u) res -= 0x60;
    return (uint8_t)(res & 0xFF);
}

/*
 * @routine $008ED6
 *
 * One step of a bonus count: `end` (A0, odd) is one past three BCD bytes
 * (the long at end - 3 holds them and the byte at end). A button newly
 * pressed by either player (the high nibble of $FFFC09 | $FFFC0B) clears
 * that long and returns true. Otherwise, a zero long returns false (the
 * count is done); else the three bytes go down by 100 (SBCD from the
 * bytes 00 01 00 at $008ED2), the tick sound $0445 is requested unless
 * bit 0 of $FFFC11 is clear, and it returns true. True is the original's
 * C set; its callers ($008BFC, $008C56, $008CB0 in $00897E) read C alone.
 */
bool sor2_tally_step(uint32_t end) {
    if (((sor2_r8(PAD_PRESSED_1) | sor2_r8(PAD_PRESSED_2)) & 0xF0u) != 0u) {
        sor2_w32(end - 3u, 0u);
        return true;
    }
    if (sor2_r32(end - 3u) == 0u) return false;
    unsigned x = 0u;
    for (unsigned i = 0; i < 3u; i++) {
        const uint32_t at = end - 1u - i;
        sor2_w8(at, sor2_bcd_sub(sor2_r8(at), *sor2_data(STEP_BCD + 2u - i, 1u), &x));
    }
    if ((sor2_r8(SOUND_OFF) & 0x01u) != 0u) sor2_sound_request(SOUND_TICK);
    return true;
}
