/*
 * A run of one word through the VDP data port (M2.2b), as the boot code's
 * screen set-up writes it. Port writes go out in the original's order and
 * sizes (sor2_vdp_data_words: the same words as one at a time).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

/*
 * @routine $0016C2
 *
 * The VDP write command `cmd` (D5, a long to the control port), then the
 * word `word` (D6.W) `count` + 1 times (D7.W, a DBF count) to the data
 * port. Its one caller ($022A6A, with $40000003, $E1A8 and $06FF) restores
 * SR and reads none of the registers it leaves (D7.W = $FFFF).
 */
void sor2_vdp_fill_words(uint32_t cmd, uint16_t word, uint16_t count) {
    /* The same words in order, 64 a call: one call a word cost the ending's
     * picture changes about 1,500 FRT/128 ticks on the Saturn
     * (research/m2.3-video.md). */
    enum { CHUNK = 64u };
    uint8_t be[2u * CHUNK];
    for (uint32_t i = 0; i < CHUNK; i++) {
        be[2u * i] = (uint8_t)(word >> 8);
        be[2u * i + 1u] = (uint8_t)word;
    }
    sor2_vdp_ctrl32(cmd);
    for (uint32_t left = (uint32_t)count + 1u; left != 0u;) {
        const uint32_t k = left < CHUNK ? left : CHUNK;
        sor2_vdp_data_words(be, k);
        left -= k;
    }
}
