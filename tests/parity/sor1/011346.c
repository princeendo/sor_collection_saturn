/*
 * $011346 sor1_flash_step: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA5D 01 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 00
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 00 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 00
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 02 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 00
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 00
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 01
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 02
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 03
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 04
 * @sweep FFFF00 0 0 --set8 FFFA5D 00 --set8 FFFA0C 01 --set8 FFFA0B 01 --set8 FFFA0A 07 --set8 FFFB1A 00 --set8 FFFB1B 05
 * @mutant s/step >= 5u/step >= 4u/
 * @mutant s/step >= 5u/step >= 6u/
 * @mutant s/0x180u/0x100u/
 * @mutant s/sor1_r8(0xFFFA5Du) != 0u || //
 * @mutant s/ || sor1_r8(0xFFFA0Cu) == 0u//
 * @mutant s/0x01139Eu + step \* 8u/0x01139Eu + step * 6u/
 * @mutant s/0xFFFA0Bu, sor1_r8(0xFFFA0Au)/0xFFFA0Bu, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    (void)in;
    sor1_flash_step();
    return true;
}

SOR1_PARITY_ENTRY(0x011346u, call, "sor1_flash_step", 0u)
