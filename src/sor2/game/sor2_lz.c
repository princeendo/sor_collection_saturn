/*
 * The game's LZ decompressor (M2.2b): stage and enemy graphics from the
 * cartridge to a work RAM buffer ($FFA900, for instance), which the callers
 * then hand to the VDP by DMA. The packs hold every stream the routes
 * unpack already unpacked (tools/pack/sor2_lz.py at build time, the master
 * plan's .PAK stage packs), so the port copies instead of decoding.
 */
#include <string.h>

#include "sor2_game.h"

/*
 * @routine $0030C0
 *
 * Decompress the stream at `src` (A0) to work RAM at `dst` (A1). The
 * stream is a list of blocks: a little-endian length word, opcodes, then a
 * flag byte (nonzero: another block follows); tools/pack/sor2_lz.py
 * decodes it. Here the stage's packs give the output and the stream's
 * packed length, so the work RAM ends as the original leaves it. A stream
 * no loaded pack holds is a fault (sor2_data's diagnostic). It saves and
 * restores D0-D2 and A2. Callers read A1, the end of the output ($00F6F0
 * takes the length from it); A0, past the final flag byte, is returned
 * with it.
 */
sor2_lz_t sor2_decompress(uint32_t src, uint32_t dst) {
    uint32_t size, packed;
    const uint8_t *out = sor2_unpacked(src, &size, &packed);
    if (out == 0 || (dst & 0xFFFFu) + size > 0x10000u) {
        (void)sor2_data(src, 0x10000u); /* reports the fault */
        return (sor2_lz_t){src, dst};
    }
    memcpy(&g_wram[dst & 0xFFFFu], out, size);
    return (sor2_lz_t){src + packed, dst + size};
}
