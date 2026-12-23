/*
 * $013FFC sor1_screen_part: the object A1; D0 and D1.
 *
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 1F --set8 FFD92C 01 --set8 FFD92D 39 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 01 --set8 FFD929 20 --set8 FFD92C 01 --set8 FFD92D 38 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 00 --set8 FFD92C 00 --set8 FFD92D 00 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 80 --set8 FFD929 00 --set8 FFD92C 80 --set8 FFD92D 00 --setreg A1 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 80 --set8 FFD929 A0 --set8 FFD92C 81 --set8 FFD92D 21 --setreg A1 FFFFD900
 * @mutant s/0xA0u) < 0x80/0xA0u) <= 0x80/
 * @mutant s/0xA0u) < 0x80/0xA0u) < 0x7F/
 * @mutant s/0x121u) < 0x18/0x121u) <= 0x18/
 * @mutant s/0x121u) < 0x18/0x121u) < 0x17/
 * @mutant s/(int16_t)(uint16_t)(sor1_r16(object + 0x28u)/(sor1_r16(object + 0x28u)/
 * @mutant s/(int16_t)(uint16_t)(sor1_r16(object + 0x2Cu)/(sor1_r16(object + 0x2Cu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    bool low;
    const bool x = sor1_screen_part(in->a[1], &low);
    return x == ((ref->end.d[0] & 0xFFFFu) != 0u) && low == ((ref->end.d[1] & 0xFFFFu) != 0u);
}

SOR1_PARITY_ENTRY(0x013FFCu, call, "sor1_screen_part", 0u)
