/*
 * $001546 sor1_title_choice: no arguments, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA09 00 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFA09 00 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFA09 00 --set8 FFFC0A 80
 * @sweep FFFF00 0 0 --set8 FFFA09 01 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFA09 01 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFA09 01 --set8 FFFC0A 80
 * @sweep FFFF00 0 0 --set8 FFFA09 02 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFA09 02 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFA09 02 --set8 FFFC0A 80
 * @sweep FFFF00 0 0 --set8 FFFA09 03 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFA09 03 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFA09 03 --set8 FFFC0A 80
 * @mutant /sor1_title_choice(/,/^}/s/== 1u, set/== 2u, set/
 * @mutant /sor1_title_choice(/,/^}/s/!= 0u;/== 0u;/
 * @mutant /sor1_title_choice(/,/^}/s/one != set/one == set/
 * @mutant /sor1_title_choice(/,/^}/s/3u : 1u/2u : 1u/
 * @mutant /sor1_title_choice(/,/^}/s/3u : 1u/3u : 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_title_choice();
    return true;
}

SOR1_PARITY_ENTRY(0x001546u, call, "sor1_title_choice", 0u)
