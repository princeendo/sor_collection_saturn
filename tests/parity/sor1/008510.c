/*
 * $008510 sor1_nemesis_send: no argument, no result. The bytes of D-141 are left out, but the next
 * address in the queue is compared when a stream ends. The 68000 moves the address at
 * $FFDCD0 along the packed bytes; the native code wants the stream's own.
 *
 * @dead $FFDCD0 $FFDCD3
 * @dead $FFDD10 $FFDD27
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFDD28 00 --set8 FFDD29 00
 * @sweep FFFF00 0 0 --set8 FFDCD0 00 --set8 FFDCD1 02 --set8 FFDCD2 B9 --set8 FFDCD3 3C --set8 FFDCD4 C1 --set8 FFDCD5 20 --set8 FFDD28 00 --set8 FFDD29 31 --set8 FFDD10 00 --set8 FFDD11 00 --set8 FFDD12 82 --set8 FFDD13 5E --set8 FFDD16 00 --set8 FFDD17 08 --set8 FFDD1B 02 --set8 FFDD22 2A --set8 FFDD23 AA --set8 FFDD26 00 --set8 FFDD27 0F --set8 FFF6AA 04 --set8 FFF6AB 70 --set8 FFF6B4 04 --set8 FFF6B5 70 --set8 FFF6BE 04 --set8 FFF6BF 70 --set8 FFF74E 05 --set8 FFF74F 30 --set8 FFDD1C 22 --set8 FFDD1D 22 --set8 FFDD1E 22 --set8 FFDD1F 22
 * @sweep FFFF00 0 0 --set8 FFDCD0 00 --set8 FFDCD1 07 --set8 FFDCD2 0A --set8 FFDCD3 75 --set8 FFDCD4 C1 --set8 FFDCD5 20 --set8 FFDCD6 00 --set8 FFDCD7 01 --set8 FFDCD8 23 --set8 FFDCD9 45 --set8 FFDCDA C3 --set8 FFDCDB 40 --set8 FFDD28 00 --set8 FFDD29 01 --set8 FFDD10 00 --set8 FFDD11 00 --set8 FFDD12 82 --set8 FFDD13 54 --set8 FFDD16 00 --set8 FFDD17 01 --set8 FFDD1B 0F --set8 FFDD22 40 --set8 FFDD23 00 --set8 FFDD26 00 --set8 FFDD27 0D --set8 FFF600 04 --set8 FFF601 70 --set8 FFF61A 04 --set8 FFF61B 70 --set8 FFF7BC 08 --set8 FFF7BD 60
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
