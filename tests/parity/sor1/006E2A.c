/*
 * $006E2A sor1_blown: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD960 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD960 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD928 00 --set8 FFD929 5F --set8 FFD924 00 --set8 FFD925 04 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD91C FF --set8 FFD91D F6 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD928 00 --set8 FFD929 60 --set8 FFD924 00 --set8 FFD925 04 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD91C FF --set8 FFD91D F6 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD928 00 --set8 FFD929 61 --set8 FFD924 00 --set8 FFD925 04 --set8 FFD926 00 --set8 FFD927 00 --set8 FFD91C FF --set8 FFD91D F6 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD928 00 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFD928 01 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFD928 00 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFD928 01 --set8 FFD929 00 --setreg A0 FFFFD900
 * @mutant / sor1_blown(/,/^}/s/case 0u: paper_start(object); break;/case 0u: paper_go(object); break;/
 * @mutant / sor1_blown(/,/^}/s/case 1u: paper_go(object); break;/case 1u: paper_fly(object); break;/
 * @mutant / sor1_blown(/,/^}/s/case 2u: paper_fly(object); break;/case 2u: paper_rest(object); break;/
 * @mutant / sor1_blown(/,/^}/s/case 3u: paper_rest(object); break;/case 3u: paper_fly(object); break;/
 * @mutant s/0x60u) != 0u ? 2u : 0u/0x60u) != 0u ? 0u : 2u/
 * @mutant s/0x06D32Eu, sor1_r8/0x06D2E6u, sor1_r8/
 * @mutant s/0x24u, 4u/0x24u, 5u/
 * @mutant s/0xFFF6u/0xFFF7u/
 * @mutant s/0x20u, 2u/0x20u, 3u/
 * @mutant s/< 0x60u) {/<= 0x60u) {/
 * @mutant s/< 0x60u) {/< 0x5Fu) {/
 * @mutant s/0xFFFFE800u/0xFFFFE000u/
 * @mutant s/if (!sor1_near_screen(object)) sor1_container_end/if (sor1_near_screen(object)) sor1_container_end/
 * @mutant s/if (sor1_r16(0xFFFA1Au) != 0u) sor1_w8(object + STATE, 3u);/;/
 * @mutant s/^    bits_set(object, 0x40u);$/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_blown(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006E2Au, call, "sor1_blown", 0u)
