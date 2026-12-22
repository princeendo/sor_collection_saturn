/*
 * $008510 sor1_nemesis_send: no argument, no result. The bytes of D-141 are left out, but the next
 * address in the queue is compared when a stream ends. The 68000 moves the address at
 * $FFDCD0 along the packed bytes; the native code wants the stream's own.
 *
 * @dead $FFDCD0 $FFDCD3
 * @dead $FFDD10 $FFDD27
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFDD28 00 --set8 FFDD29 00
 * @mutant s/(uint32_t)left \* TILE, /(uint32_t)now * TILE, /
 * @mutant s/left < 5u ? left : 5u/left < 4u ? left : 4u/
 * @mutant s/6u - now/5u - now/
 * @mutant s/vram >> 14/0u/
 * @mutant s/at + 6u/at + 4u/
 * @mutant s/+ 5u \* TILE/+ 4u * TILE/
 */
#include <string.h>

#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    uint32_t at = sor1_r32(0xFFDCD0u) & 0xFFFFFFu, size, packed;
    for (uint32_t start = at; sor1_r16(0xFFDD28u) != 0u && at - start < 0x4000u; start--) {
        if (sor1_unpacked(start, &size, &packed) == 0) continue;
        if (at - start <= packed + 2u) sor1_w32(0xFFDCD0u, start);
        break;
    }
    const bool ran = sor1_r16(0xFFDD28u) != 0u;
    sor1_nemesis_send();
    if (!ran || sor1_r16(0xFFDD28u) != 0u) return true;
    return memcmp(&g_wram[0xDCD0], &ref->end.wram[0xDCD0], 4u) == 0;
}

SOR1_PARITY_ENTRY(0x008510u, call, "sor1_nemesis_send", 0u)
