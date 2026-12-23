/*
 * $0188BE sor1_bonus_skip: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 01 --set8 FFFC04 7F --set8 FFFC08 80 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 02 --set8 FFFC04 00 --set8 FFFC08 80 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 02 --set8 FFFC04 80 --set8 FFFC08 7F --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 03 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 03 --set8 FFFC04 00 --set8 FFFC08 80 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 03 --set8 FFFC04 7F --set8 FFFC08 7F --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFB4C 00 --set8 FFFB4D 20 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 13 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 14 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 51 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB4C 00 --set8 FFFB4D 52 --set8 FFFF18 01 --set8 FFFC04 80 --set8 FFFC08 00 --set8 FFFB00 37 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 20 --set8 FFFF13 00 --set8 FFFC3F 05 --set8 FFFC43 07 --set8 FFFC47 09
 * @mutant s/0xFFFF02u) == 7u ||/0xFFFF02u) == 6u ||/
 * @mutant s/< 0x14u/<= 0x14u/
 * @mutant s/>= 0x52u/>= 0x51u/
 * @mutant s/>= 0x52u/> 0x52u/
 * @mutant s/(playing \& 1u) != 0u ? sor1_r8/true ? sor1_r8/
 * @mutant s/(playing \& 2u) != 0u ? sor1_r8/true ? sor1_r8/
 * @mutant s/pads \& 0x80u/pads \& 0xFFu/
 * @mutant s/^    sor1_panel_number(0xFFFB00u);$//
 * @mutant s/0xFFFA4Fu, 2u/0xFFFA4Fu, 1u/
 * @mutant s/0xFFFB4Cu, 0x52u/0xFFFB4Cu, 0x53u/
 * @mutant s/if ((playing \& 2u) != 0u) sor1_bonus_add_second/if ((playing \& 1u) != 0u) sor1_bonus_add_second/
 * @mutant s/if ((playing \& 1u) != 0u) bonuses_add/if ((playing \& 2u) != 0u) bonuses_add/
 * @mutant s/from <= 0xFFFC48u/from < 0xFFFC48u/
 * @mutant s/0xFFFF0Cu/0xFFFF14u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_skip();
    return true;
}

SOR1_PARITY_ENTRY(0x0188BEu, call, "sor1_bonus_skip", 0u)
