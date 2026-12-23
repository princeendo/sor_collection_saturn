/*
 * $003FCC sor1_special_call: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 BF --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 00 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 01 --set8 FFB833 00 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 01 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA0D 01 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA0D 00 --set8 FFFA14 01 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 01 --set8 FFFA14 01 --set8 FFFA15 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 00 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 01 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA51 01 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE1A8 11 --set8 FFE1A9 11 --set8 FFE1AA 11 --set8 FFE1AB 11 --set8 FFE1AC 11 --set8 FFE1AD 11 --set8 FFE1AE 11 --set8 FFE1AF 11 --set8 FFE1AE 11 --set8 FFE1AF 11 --set8 FFE1B0 11 --set8 FFE1B1 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 40 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFA1F 00 --set8 FFB84B FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA0D 00 --set8 FFFA14 00 --set8 FFFA15 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFF21 02 --set8 FFFA1C 05 --set8 FFFA41 01 --set8 FFFB40 12 --set8 FFFB41 34 --set8 FFFA44 01 --set8 FFE00E 11 --set8 FFE00F 11 --set8 FFE010 11 --set8 FFE011 11 --set8 FFE012 11 --set8 FFE013 11 --set8 FFE10E 11 --set8 FFE10F 11 --set8 FFE110 11 --set8 FFE111 11 --set8 FFE112 11 --set8 FFE113 11 --set8 FFE114 11 --set8 FFE115 11 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8D5 40 --set8 FFB8B2 00 --set8 FFB8B3 50 --set8 FFFA1F 00 --set8 FFB8CB FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFA1C 05 --set8 FFFF24 01 --set8 FFFF21 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8D5 40 --set8 FFB8B2 00 --set8 FFB8B3 50 --set8 FFFA1F 00 --set8 FFB8CB FE --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFFA1C 05 --set8 FFFF24 00 --set8 FFFF21 02 --setreg A0 FFFFB880
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFF21u : 0xFFFF24u/0xFFFF24u : 0xFFFF21u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0x40u) == 0u/0x20u) == 0u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/ || sor1_r16(player + 0x32u) == 0u//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA1Fu) != 0u || /0xFFFA1Fu) == 9u || /
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0x4Bu) & 1u/0x4Bu) \& 2u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/stage == 6u && (/stage == 5u \&\& (/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/stage == 6u && (/stage < 9u \&\& (/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA0Du) != 0u || /0xFFFA0Du) == 9u || /
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA14u) != 0u/0xFFFA16u) != 0u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/sor1_r8(0xFFFA1Au) != 0u || //
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/ || sor1_r8(left) == 0u//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/sor1_r8(left) - 1u/sor1_r8(left) - 2u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0u : 1u/1u : 0u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/    sor1_panel_counts(player);//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA51u, 0u/0xFFFA51u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA41u, 0u/0xFFFA41u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFB40u, 0u/0xFFFB40u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFA44u, 0u/0xFFFA44u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/    sor1_enemies_end();//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0x0101u/0x0100u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/    sor1_copy128(0xFFF400u, 0xFFDD80u);//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/stage == 2u/stage == 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0x0668u/0x0666u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/if (stage == 6u) return;//
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFE00Eu, 0u/0xFFE00Eu, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFE10Eu, 0u/0xFFE10Eu, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFE012u, 0u/0xFFE012u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFE112u, 0u/0xFFE112u, 1u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/stage != 4u/stage != 5u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFFFF800u/0xFFFFF900u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0x1428u/0x1429u/
 * @mutant /sor1_special_call(uint32_t player/,/^}/s/0xFFE1AEu, 0u/0xFFE1AEu, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_special_call(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x003FCCu, call, "sor1_special_call", 0u)
