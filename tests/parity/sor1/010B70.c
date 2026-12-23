/*
 * $010B70 sor1_message_sprites: where the next sprite goes A2, the same after it.
 *
 * @sweep FFFF00 0 0 --set8 FFFA4C 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF44 00 --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @sweep FFFF00 0 0 --set8 FFFA4C 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF44 80 --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @sweep FFFF00 0 0 --set8 FFFA4C 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF44 00 --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @sweep FFFF00 0 0 --set8 FFFA4C 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF44 80 --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @sweep FFFF00 0 0 --set8 FFFA4C FF --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF44 7F --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @sweep FFFF00 0 0 --set8 FFFA4C 01 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF44 00 --set8 FFFA02 05 --set8 FFFA03 41 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22
 * @mutant s/== 0u) return next/!= 0u) return next/
 * @mutant s/0x010BB8u/0x010BC0u/
 * @mutant s/count = 8u;/count = 9u;/
 * @mutant /^uint32_t sor1_message_sprites/,/^}/s/== 7u) {$/== 6u) {/
 * @mutant s/0x010BF8u : 0x010C38u/0x010C38u : 0x010BF8u/
 * @mutant s/other ? 8u : 10u/other ? 8u : 9u/
 * @mutant s/other ? 8u : 10u/other ? 10u : 10u/
 * @mutant s/sprites, count, count/sprites, count, 1u/
 * @mutant s/0xFFFA03u) - count/0xFFFA03u) - 1u/
 * @mutant s/0xFFFA02u) + count/0xFFFA02u) + 1u/
 * @mutant s/next + count \* 8u/next + count * 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return ((sor1_message_sprites(in->a[2]) ^ ref->end.a[2]) & 0xFFFFFFu) == 0u;
}

SOR1_PARITY_ENTRY(0x010B70u, call, "sor1_message_sprites", 0u)
