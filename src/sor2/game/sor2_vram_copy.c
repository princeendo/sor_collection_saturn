/*
 * Writing tile maps and positioned text to VRAM through the VDP ports
 * (M2.2b). Writes go out in the original's order and sizes.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    VDP_DATA = 0xC00000u,
    ROW_STEP = 0x00800000u, /* one plane row ($80 bytes) in a VDP write command */
};

/* sor2_game.h's default: one sor2_vdp_data call a word (the host's
 * boundary logs each); the Saturn build's sor2_sat_io.c replaces it. */
__attribute__((weak)) void sor2_vdp_data_words(const uint8_t *be, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) sor2_vdp_data(sor2_be16(be + 2u * i));
}

/*
 * @routine $0017D0
 *
 * Write a map of `rows` + 1 rows (D6.W, a DBF count) of `cols` + 1 tile
 * words (D7.W) from `src` (A6): each row from the VDP write command `cmd`
 * (D5) on, one row ($00800000) further each time. Returns the end of the
 * words (A6), which a caller may go on from; its callers ($005946,
 * $0089F6 and others) read no other register it leaves. A row in work RAM
 * or in one pack entry goes out as one sor2_vdp_data_words call (the same
 * words in order).
 */
uint32_t sor2_draw_tile_map(uint32_t src, uint32_t cmd, uint16_t cols, uint16_t rows) {
    const uint32_t n = (uint32_t)cols + 1u;
    do {
        sor2_vdp_ctrl32(cmd);
        /* A row in work RAM or in one pack entry: the same words, in one
         * call (word by word, the rows of an area change cost the Saturn
         * about 1,600 FRT/128 ticks; research/m2.3-video.md). */
        const uint8_t *const row = sor2_data_or_null(src, 2u * n);
        if (row != 0) {
            sor2_vdp_data_words(row, n);
            src += 2u * n;
        } else {
            uint16_t c = cols;
            do {
                sor2_vdp_data(sor2_be16(sor2_data(src, 2u)));
                src += 2u;
            } while (c-- != 0u);
        }
        cmd += ROW_STEP;
    } while (rows-- != 0u);
    return src;
}

/*
 * @routine $001AF2
 *
 * Write a positioned string at `rec` (A0): its first long is the VDP write
 * command, then the zero-terminated text ($001AFC) to the data port. Its
 * callers ($0057BE, $006FFE, $00FCAE and others) read only A1 ($C00000)
 * afterwards, or nothing.
 */
void sor2_draw_text_at(uint32_t rec) {
    sor2_vdp_ctrl32(sor2_be32(sor2_data(rec, 4u)));
    sor2_draw_text(rec + 4u, VDP_DATA);
}
