/*
 * Stage graphics loaded while the game runs (M2.2b): an LZ stream is
 * unpacked to the work RAM buffer at $FFA900 and handed to the VBlank
 * handler, which copies it to VRAM by DMA.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    DMA_BUFFER = 0xFFFFA900u,  /* the unpacked graphics */
    DMA_PENDING = 0xFFFFFC54u, /* byte; bit 0: a DMA for the VBlank handler */
    DMA_COMMAND = 0xFFFFFC56u, /* long: the VRAM write command */
    DMA_LENGTH_HI = 0xFFFFFC5Au, /* word: VDP register 20 ($94xx) */
    DMA_LENGTH_LO = 0xFFFFFC5Cu, /* word: VDP register 19 ($93xx) */
};

/*
 * @routine $00F6D0
 *
 * Load the LZ stream at `src` (A0) into VRAM by the write command `cmd`
 * (D0): wait for frames ($001A18, one at a time) until the VBlank
 * handler has cleared bit 0 of $FFFC54 (the last DMA done), unpack the
 * stream to $FFA900 ($0030C0), store the command at $FFFC56 and the DMA
 * length in words, (end - $FFA900) >> 1 as a word, as the VDP register
 * writes $9400 | high byte at $FFFC5A and $9300 | low byte at $FFFC5C,
 * wait one more frame and set bit 0 of $FFFC54. It saves and restores
 * every register; its callers ($00DEB6, $005ECE, $007C36 and others)
 * read nothing it leaves.
 */
void sor2_load_graphics(uint32_t src, uint32_t cmd) {
    do sor2_wait_frames(0u);
    while ((sor2_r8(DMA_PENDING) & 0x01u) != 0u);
    const sor2_lz_t lz = sor2_decompress(src, DMA_BUFFER);
    sor2_w32(DMA_COMMAND, cmd);
    const uint16_t words = (uint16_t)((uint16_t)(lz.dst - DMA_BUFFER) >> 1);
    sor2_w16(DMA_LENGTH_HI, (uint16_t)(0x9400u + (words >> 8)));
    sor2_w16(DMA_LENGTH_LO, (uint16_t)(0x9300u + (words & 0xFFu)));
    sor2_wait_frames(0u);
    sor2_w8(DMA_PENDING, (uint8_t)(sor2_r8(DMA_PENDING) | 0x01u));
}
