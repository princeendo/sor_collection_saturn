/*
 * $000966 sor1_next_patterns: the record A2; D7 is 1, and Z clear, when there is no room.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 01 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 01 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 01 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 00 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 00 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 00 --set8 FFFA60 01 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 01 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 A5 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 03 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 26 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 04 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 28 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 40 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 40 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 40 --set8 FFFA60 01 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 40 --set8 FFFA60 00 --set8 FFFA61 01 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 08 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 08 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 01 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 1E --set8 FFFA65 00 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 20 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 1B --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 1C --set8 FFFA65 01 --set8 FFFA66 01 --set8 FFFA67 01 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 23 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 01 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 01 --set8 FFFA67 00 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 00 --set8 FFFA67 01 --set8 FFFA68 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFA05 00 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA62 00 --set8 FFFA63 00 --set8 FFFA65 00 --set8 FFFA66 00 --set8 FFFA67 00 --set8 FFFA68 01 --setreg A2 FFFFD900
 * @mutant s/^    const uint8_t type = next\[0\] \& 0x7Fu;/    const uint8_t type = next[0];/
 * @mutant s/== 0u ? 1u : 0u, places/== 0u ? 0u : 0u, places/
 * @mutant s/sor1_r8(0xFFFA63u) == 0x1Eu/sor1_r8(0xFFFA63u) == 0x1Fu/
 * @mutant s/^        places = 1u;/        places = 2u;/
 * @mutant s/^        place = 0u;/        place = 1u; places = 2u;/
 * @mutant s/ || sor1_r8(0xFFFA63u) != 0u) {/) {/
 * @mutant s/(sor1_r8(0xFFFA05u) \& 0x40u) != 0u || sor1_r8(0xFFFA63u) != 0u) {/sor1_r8(0xFFFA63u) != 0u) {/
 * @mutant s/(art - 1u) \* 3u/(art - 1u) * 2u/
 * @mutant s/+ 0x0Bu)/+ 0x0Cu)/
 * @mutant s/| 0x20u);/| 0x00u);/
 * @mutant s/(sor1_r8(0xFFFA68u) | /(/
 * @mutant s/ | sor1_r8(0xFFFA66u)//
 * @mutant s/ | sor1_r8(0xFFFA67u)//
 * @mutant s/number \& 0x0Fu/number \& 0x3Fu/
 * @mutant s/0xFFFA65u + at) != 0u/0xFFFA64u + at) != 0u/
 * @mutant s/0xFFFB3Au, 0xFFu/0xFFFB3Au, 0xFEu/
 * @mutant s/places = 3u;/places = 2u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_next_patterns(in->a[2]) == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x000966u, call, "sor1_next_patterns", 0u)
