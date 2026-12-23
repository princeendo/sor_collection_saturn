/*
 * $00A0C2 sor1_hold_place: the object A0, the animation D0, +$4B D1, the frame D2, the distance D3. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 00 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 0 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 02 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 0 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 00 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 2 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 02 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 2 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 00 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 4 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 02 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 4 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 00 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 6 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFB809 02 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 6 --setreg D2 3 --setreg D3 1C
 * @sweep FFFF00 0 0 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFD901 04 --setreg A0 FFFFD900 --setreg D0 12FE --setreg D1 0 --setreg D2 3 --setreg D3 1C
 * @mutant s/(sor1_r8(holder + 9u) \& 2u) == 0u/(sor1_r8(holder + 9u) \& 2u) != 0u/
 * @mutant s/((offset + 2u) \& 0xFFu)/(offset + 2u)/
 * @mutant s/way == 2u || way == 6u/way == 2u/
 * @mutant s/way == 2u || way == 6u/way == 6u/
 * @mutant s/0xFBu/0xFFu/
 * @mutant s/ahead = (uint16_t)-ahead;//
 * @mutant s/0x50u, 0u);$/0x50u, 1u);/
 * @mutant s/0x0Au, frame/0x0Au, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_hold_place(in->a[0], (uint16_t)in->d[0], (uint8_t)in->d[1], (uint8_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A0C2u, call, "sor1_hold_place", 0u)
