/*
 * $009DC0 sor1_enemy_leave: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 01 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 70 --set8 FFFA62 01 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 01 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 01 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 00 --set8 FFFA6B 70 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 20 --set8 FFD949 01 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 01 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 21 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 21 --set8 FFD949 01 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 01 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 22 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 22 --set8 FFD949 01 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 01 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 23 --set8 FFD949 00 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 23 --set8 FFD949 01 --set8 FFFA60 01 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 01 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 02 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 02 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 70 --set8 FFFA62 02 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 70 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 02 --set8 FFFA61 70 --set8 FFFA62 02 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 02 --set8 FFFA61 02 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 03 --set8 FFFA6B 70 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 00 --set8 FFFA60 02 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 03 --set8 FFFA6C 03 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 24 --set8 FFD949 01 --set8 FFFA60 02 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 04 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 25 --set8 FFD949 00 --set8 FFFA60 03 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 06 --set8 FFFA6C 06 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 25 --set8 FFD949 01 --set8 FFFA60 03 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 07 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 26 --set8 FFD949 00 --set8 FFFA60 04 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 09 --set8 FFFA6C 09 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 26 --set8 FFD949 01 --set8 FFFA60 04 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 0A --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 27 --set8 FFD949 00 --set8 FFFA60 05 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 09 --set8 FFFA6C 09 --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFD900 27 --set8 FFD949 01 --set8 FFFA60 05 --set8 FFFA61 70 --set8 FFFA62 70 --set8 FFFA65 05 --set8 FFFA66 06 --set8 FFFA67 07 --set8 FFFA6A 70 --set8 FFFA6B 70 --set8 FFFA6C 0A --set8 FFFA6D 06 --set8 FFFA6E 07 --set8 FFFA6F 08 --setreg A0 FFFFD900
 * @mutant s/== 0u ? 1u : 0u;$/== 1u ? 1u : 0u;/
 * @mutant s/while (i < 2u/while (i < 1u/
 * @mutant s/i = 2u;/i = 1u;/
 * @mutant s/0xFFFA6Au)) i = 0u/0xFFFA6Au)) i = 1u/
 * @mutant s/0xFFFA6Bu)) i = 1u/0xFFFA6Bu)) i = 0u/
 * @mutant s/0xFFFA70u) + 1u/0xFFFA70u) + 2u/
 * @mutant s/(colours \& 0x80u) != 0u/false/
 * @mutant s/    else return;/    else i = 0u;/
 * @mutant s/sor1_r8(0xFFFA65u + i) - 1u/sor1_r8(0xFFFA65u + i)/
 * @mutant s/+ sor1_r8(enemy + 0x49u));$/+ 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_leave(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x009DC0u, call, "sor1_enemy_leave", 0u)
