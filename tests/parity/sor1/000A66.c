/*
 * $000A66 sor1_next_colours: the record A2; D7 is 1, and Z clear, when there is no room.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 02 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 02 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 02 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 A5 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 A5 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 08 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 24 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 85 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 84 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 04 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 82 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 02 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 82 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 82 --set8 FFFA05 40 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 82 --set8 FFFA05 00 --set8 FFFA63 01 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 82 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 26 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 40 --set8 FFFA63 00 --set8 FFFA6A 01 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 40 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 01 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 40 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 00 --set8 FFFA63 01 --set8 FFFA6A 01 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 00 --set8 FFFA63 01 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 20 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 20 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 01 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 01 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 00 --set8 FFFA6E 00 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 02 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 00 --set8 FFFA6D 01 --set8 FFFA6E 00 --set8 FFFA6F 00 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 12 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 12 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD900 55 --set8 FFD901 00 --set8 FFD902 00 --set8 FFD903 04 --set8 FFFA05 00 --set8 FFFA63 00 --set8 FFFA6A 00 --set8 FFFA6B 00 --set8 FFFA6C 04 --set8 FFFA6D 01 --set8 FFFA6E 01 --set8 FFFA6F 01 --setreg A2 FFFFD900
 * @mutant s/^    const uint8_t type = next\[0\] \& 0x7Fu;/    const uint8_t type = next[0];/
 * @mutant s/if (third \&\& second) return false;//
 * @mutant s/colours \&= 0x7Fu;//
 * @mutant s/second ? 1u : 0u, end/second ? 0u : 0u, end/
 * @mutant s/third ? 3u : 2u;/3u;/
 * @mutant s/third ? 2u : second/third ? 1u : second/
 * @mutant s/sor1_r8(0xFFFA6Du + at) != 0u/sor1_r8(0xFFFA6Eu + at) != 0u/
 * @mutant s/if (at != 2u) list/if (at != 3u) list/
 * @mutant s/(sor1_r8(0xFFFA05u) \& 0x40u) != 0u || sor1_r8(0xFFFA63u) != 0u;/sor1_r8(0xFFFA63u) != 0u;/
 * @mutant s/ || sor1_r8(0xFFFA63u) != 0u;/;/
 * @mutant s/(sor1_r8(0xFFFA6Du) | sor1_r8(0xFFFA6Fu))/sor1_r8(0xFFFA6Du)/
 * @mutant s/(sor1_r8(0xFFFA6Du) | sor1_r8(0xFFFA6Fu))/sor1_r8(0xFFFA6Fu)/
 * @mutant s/colours != sor1_r8(0xFFFA6Cu) \&\& //
 * @mutant s/sor1_w8(0xFFFA6Au, colours);//
 * @mutant s/(colours >> 4) \* 4u/0u/
 * @mutant s/0xFFFB3Cu, 2u/0xFFFB3Cu, 1u/
 * @mutant s/number \& 0x0Fu/number \& 0x1Fu/
 * @mutant s/at \* 2u, 2u/at * 0u, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_next_colours(in->a[2]) == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x000A66u, call, "sor1_next_colours", 0u)
