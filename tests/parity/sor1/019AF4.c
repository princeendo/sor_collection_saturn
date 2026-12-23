/*
 * $019AF4 sor1_plane_draw: the plane A1, the block map A2, the queue A3. No result.
 *
 * @sweep FFFF00 0 0 --set8 2 04 --set8 3 80
 * @sweep FFFF00 0 0 --set8 FFE00E 00 --set8 FFE00F 00 --set8 FFE02E 00 --set8 FFE02F 40 --set8 FFE042 00 --set8 FFE043 00 --set8 FFE044 00 --set8 FFE045 01 --set8 FFE046 00 --set8 FFE047 00 --set8 FFE050 01 --set8 FFE051 00 --set8 FFE058 00 --set8 FFE059 00 --set8 FFE062 02 --set8 FFE063 00 --set8 FFEB04 00 --set8 FFEB05 00 --set8 FFEB20 00 --set8 FFEB21 00 --set8 FFEC40 00 --set8 FFEC41 00 --set8 FFECE0 00 --set8 FFECE1 00 --setreg A1 FFFFE000 --setreg A2 FFFF0000 --setreg A3 FFFFEA00
 * @sweep FFFF00 0 0 --set8 FFE002 04 --set8 FFE003 C0 --set8 FFE00E 04 --set8 FFE00F 80 --set8 FFE02E 00 --set8 FFE02F 40 --set8 FFE032 00 --set8 FFE033 FF --set8 FFE034 40 --set8 FFE035 00 --set8 FFE042 00 --set8 FFE043 02 --set8 FF0046 02 --set8 FF1206 02 --set8 FF1246 01 --set8 FF1446 01 --set8 FF4008 11 --set8 FF4010 22 --set8 FFEB04 00 --set8 FFEB05 00 --set8 FFEB20 00 --set8 FFEB21 00 --set8 FFEC40 00 --set8 FFEC41 00 --set8 FFECE0 00 --set8 FFECE1 00 --setreg A1 FFFFE000 --setreg A2 FFFF0000 --setreg A3 FFFFEA00
 * @mutant s/0x42u) == 2u/0x42u) == 9u/
 * @mutant s/row < 16u/row < 15u/
 * @mutant s/x, 0x500u, 0x600u/x, 0x400u, 0x600u/
 * @mutant s/x, 0x500u, 0x600u/x, 0x500u, 0x500u/
 * @mutant s/sor1_r16(plane + 2u) - 0x60u/sor1_r16(plane + 2u) - 0x50u/
 * @mutant s/0x0Au) - 0x60u);/0x0Au) - 0x50u);/
 * @mutant s/0x2Eu) << 4/0x2Eu) << 3/
 * @mutant s/i <= last;/i < last;/
 * @mutant s/i \* 0x12u/i * 0u/
 * @mutant s/row <= last_row/row < last_row/
 * @mutant s/x, width, 0x100u/x, width, 0x80u/
 * @mutant s/plane + 0x0Eu, y);/plane + 0x0Eu, 0u);/
 * @mutant s/+ 0x10u));/+ 0x20u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_plane_draw(in->a[1], in->a[2], in->a[3]);
    return true;
}

SOR1_PARITY_ENTRY(0x019AF4u, call, "sor1_plane_draw", 1u)
