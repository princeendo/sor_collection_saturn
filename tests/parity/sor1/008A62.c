/*
 * $008A62 sor1_credits_roll: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE00E 00 --set8 FFE00F 00 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 00 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 FE
 * @sweep FFFF00 0 0 --set8 FFE00E 00 --set8 FFE00F 10 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 01 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 FE
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 20 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 02 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 03 --set8 FFD904 FE
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 20 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 12 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 03 --set8 FFD904 FE
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 20 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 12 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 FF
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 20 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 12 --set8 FFD901 FF
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 28 --set8 FFE010 00 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 12 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 FF
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 20 --set8 FFE010 80 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 12 --set8 FFD901 01 --set8 FFD902 02 --set8 FFD903 FF
 * @sweep FFFF00 0 0 --set8 FFE00E 00 --set8 FFE00F 10 --set8 FFE010 80 --set8 FFE011 00 --set8 FFF922 FF --set8 FFF923 FF --set8 FFF924 D9 --set8 FFF925 00 --set8 FFF910 00 --set8 FFF911 12 --set8 FFF974 12 --set8 FFF975 34 --set8 FFF976 12 --set8 FFF977 34 --set8 FFF978 12 --set8 FFF979 34 --set8 FFD900 01 --set8 FFD901 02 --set8 FFD902 FF
 * @mutant s/(at \& 0x0Fu) == 0u \&\&/(at \& 7u) == 0u \&\&/
 * @mutant s/ \&\& sor1_r16(SCROLL + 2u) == 0u//
 * @mutant s/0x4004u/0x4000u/
 * @mutant s/0xF0u) \& 0xF0u/0xE0u) \& 0xF0u/
 * @mutant s/letter == 0xFFu/letter == 0xFEu/
 * @mutant s/0x87C0u/0x07C0u/
 * @mutant s/left = 40/left = 39/
 * @mutant s/left = 40/left = 41/
 * @mutant s/sor1_w16(to - 2u, 0u)/sor1_w16(to, 0u)/
 * @mutant s/sor1_w32(TEXT, text)/sor1_w32(TEXT, text - 1u)/
 * @mutant s/+ 0x8000u/+ 0x10000u/
 * @mutant s/at == (uint32_t)/at >= (uint32_t)/
 * @mutant s/^                next_step();/                ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_credits_roll();
    return true;
}

SOR1_PARITY_ENTRY(0x008A62u, call, "sor1_credits_roll", 0u)
