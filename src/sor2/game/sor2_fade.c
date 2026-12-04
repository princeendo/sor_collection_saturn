/*
 * Palette fades into the palette buffer at $FFEC00 (M2.2b), which the
 * VBlank handler sends to CRAM when $FFFC4B is set.
 */
#include "sor2_game.h"

enum {
    PALETTE_BUFFER = 0xFFFFEC00u,
    PALETTE_DIRTY = 0xFFFFFC4Bu, /* byte: $FF, send the buffer */
    RED = 0x000Eu,               /* a colour word's three 3-bit channels (bit 0 of each unused) */
    GREEN = 0x00E0u,
    BLUE = 0x0E00u,
};

/* One channel of `colour` darkened by `step`, not below 0 (the original's SUB.W, BPL). */
static uint16_t darken(uint16_t colour, uint16_t mask, uint16_t step) {
    const uint16_t c = (uint16_t)(colour & mask);
    return c < step ? 0u : (uint16_t)(c - step);
}

/*
 * @routine $0018D0
 *
 * Write `count` + 1 colours (D7.W, a DBF count) from `src` (A6; cartridge
 * data or work RAM) to the palette buffer at $FFEC00 + `offset` (D6.W,
 * signed), each channel darkened by 2 * (`level` & 7) (D5.W) steps of
 * its value and clamped at 0; then set $FFFC4B. Its callers ($001860,
 * $0088B0, $014A82 and the others) reload or do not read A3, A6, D0-D7
 * after it.
 */
void sor2_fade_palette(uint32_t src, uint16_t offset, uint16_t level, uint16_t count) {
    const uint16_t step = (uint16_t)((level & 7u) << 1);
    uint32_t dst = PALETTE_BUFFER + (uint32_t)(int32_t)(int16_t)offset;
    do {
        const uint16_t colour = sor2_be16(sor2_data(src, 2u));
        src += 2u;
        sor2_w16(dst, (uint16_t)(darken(colour, RED, step) | darken(colour, GREEN, (uint16_t)(step << 4)) |
                                 darken(colour, BLUE, (uint16_t)(step << 8))));
        dst += 2u;
    } while (count-- != 0u);
    sor2_w8(PALETTE_DIRTY, 0xFFu);
}
