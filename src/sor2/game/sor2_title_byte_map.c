/*
 * A tile map of bytes written to VRAM through the VDP ports (M2.2b), for
 * the title and menu screens. Writes go out in the original's order and
 * sizes.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    ROW_STEP = 0x00800000u, /* one plane row ($80 bytes) in a VDP write command */
};

/*
 * @routine $0017AE
 *
 * Write a map of `rows` + 1 rows (D6.W, a DBF count) of `cols` + 1 tiles
 * (D7.W) from bytes at `src` (A6): each row from the VDP write command
 * `cmd` (D5) on, one row ($00800000) further each time; each tile is the
 * byte with `attr`'s high byte above it (the caller's D4.W, of which the
 * original replaces only the low byte). Returns the end of the bytes (A6),
 * as $0017D0 does; its callers ($006FE6, $0072CA and others) set D4-D7
 * and A6 again before each call and read no other register it leaves.
 */
uint32_t sor2_draw_byte_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows, uint16_t attr) {
    do {
        sor2_vdp_ctrl32(cmd);
        uint16_t c = cols;
        do {
            sor2_vdp_data((uint16_t)((attr & 0xFF00u) | *sor2_data(src++, 1u)));
        } while (c-- != 0u);
        cmd += ROW_STEP;
    } while (rows-- != 0u);
    return src;
}
