/*
 * $008E2C sor1_credits_man: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFF91C 01 --set8 FFF910 00 --set8 FFF911 04 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFF91C 02 --set8 FFF910 00 --set8 FFF911 04 --setreg A0 FFFFD900
 * @mutant / sor1_credits_man(/,/^}/s/case 0u: credits_man_start(object); break;/case 0u: credits_man_act(object); break;/
 * @mutant / sor1_credits_man(/,/^}/s/case 2u: credits_man_act(object); break;/case 2u: credits_man_end(object); break;/
 * @mutant / sor1_credits_man(/,/^}/s/case 3u: credits_man_end(object); break;/case 3u: credits_man_act(object); break;/
 * @mutant s/0x008E6Eu/0x008E72u/
 * @mutant s/| 2u);/| 1u);/
 * @mutant s/sor1_be16(place + 2)/sor1_be16(place)/
 * @mutant s/0x008E62u/0x008E66u/
 * @mutant s/0x4100u/0x4000u/
 * @mutant s/| 4u);/| 8u);/
 * @mutant s/0x5Au/0x5Bu/
 * @mutant s/object + 4u), 2u/object + 4u), 0u/
 * @mutant s/if (left != 0u) return;/if (left == 0u) return;/
 * @mutant s/(0xFFF910u) + 2u/(0xFFF910u) + 1u/
 * @mutant s/object + 4u), 0u/object + 4u), 2u/
 * @mutant s/^    next_state(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_credits_man(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x008E2Cu, call, "sor1_credits_man", 0u)
