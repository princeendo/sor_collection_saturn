/*
 * The palette buffer at $FFEC00 (M2.2b), which the VBlank handler sends to
 * CRAM when $FFFC4B is set.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    PALETTE_BUFFER = 0xFFFFEC00u,
    PALETTE_DIRTY = 0xFFFFFC4Bu, /* byte: $FF, send the buffer */
};

/*
 * @routine $001808
 *
 * Load colours into the palette buffer from the record at `src` (A6): a
 * byte offset into $FFEC00, a byte n, then n + 1 colour words. Sets
 * $FFFC4B. It restores A3; its callers ($0058D2, $00DEBE, $011E4C and
 * others) read neither A6 (left past the record) nor D7.
 */
void sor2_load_palette(uint32_t src) {
    sor2_w8(PALETTE_DIRTY, 0xFFu);
    const uint8_t *head = sor2_data(src, 2u);
    const uint32_t n = (uint32_t)head[1] + 1u;
    const uint8_t *colours = sor2_data(src + 2u, n * 2u);
    uint32_t dst = PALETTE_BUFFER + head[0];
    for (uint32_t i = 0; i < n; i++, dst += 2u) {
        sor2_w16(dst, sor2_be16(colours + 2u * i));
    }
}
