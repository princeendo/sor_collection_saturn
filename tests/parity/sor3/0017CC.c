/*
 * @dead FFF490 FFF493 the running stream: its address here, there the place in the packed bytes
 * @dead FFF4D0 FFF4E7 what the original keeps of the packed bytes
 * @fixed 0017CC how many tiles are left goes with the place in the packed bytes, which the C has not
 * @fixed 0014B0 read by it from the running stream's code table; the C has the tiles unpacked
 * @fixed 0014C4 the same
 * @try FFF4E8.w=0
 * @try FFF4C0.l=? FFF4C4.l=? FFF4C8.l=?
 * @try FFF494.w=? x4
 * @mutant sor3_w16(TILES_NOW, 0u) => sor3_w32(TILES_NOW, 0u)
 * @mutant at < STREAM + 48u => at <= STREAM + 48u
 * @mutant left * TILE, now => now * TILE, now
 * @mutant left < 5u ? left : 5u => left < 4u ? left : 4u
 * @mutant 6u - now => 5u - now
 * @mutant at + 6u => at + 4u
 * @mutant vram >> 14 => 0u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(0017CC) {
    if (sor3_r16(0xFFF4E8) != 0u) sor3_w32(0xFFF490, sor3_spec_stream_before(sor3_r32(0xFFF490)));
    const uint32_t stream = sor3_r32(0xFFF490);
    sor3_queue_send();
    if (sor3_r16(0xFFF4E8) != 0u || (in->wram[0xF4E8] | in->wram[0xF4E9]) == 0u) return sor3_r32(0xFFF490) == stream;
    /* After a stream's last tile its place holds the next one's address. */
    return sor3_r32(0xFFF490) == sor3_be32(&ref->end.wram[0xF490]);
}
