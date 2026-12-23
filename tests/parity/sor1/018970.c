/*
 * $018970 sor1_bonus_add_second: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 03 --set8 FFFC4F 00 --set8 FF6054 00 --set8 FF6055 00 --set8 FF60A4 00 --set8 FF60A5 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 03 --set8 FFFC4F 00 --set8 FF6054 00 --set8 FF6055 00 --set8 FF60A4 00 --set8 FF60A5 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 03 --set8 FFFC4F 00 --set8 FF6054 00 --set8 FF6055 00 --set8 FF60A4 00 --set8 FF60A5 00
 * @mutant s/bonuses_add(0xFFFF14u)/bonuses_add(0xFFFF0Cu)/
 * @mutant s/0xFFFF02u) != 7u/0xFFFF02u) != 6u/
 * @mutant s/0xFF6054u, 0x06C0u/0xFF6054u, 0x06C2u/
 * @mutant s/0xFF60A4u, 0x06C1u/0xFF60A4u, 0x06C2u/
 * @mutant s/0xFFFF14u, 0xFFFC50u/0xFFFF14u, 0xFFFC4Cu/
 * @mutant s/from = 0xFFFC40u; from/from = 0xFFFC44u; from/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_add_second();
    return true;
}

SOR1_PARITY_ENTRY(0x018970u, call, "sor1_bonus_add_second", 0u)
