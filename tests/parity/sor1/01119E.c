/*
 * $01119E sor1_cycles_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFEE0E 11 --set8 FFEE1C 11 --set8 FFEE2A 11 --set8 FFEE38 11
 * @mutant s/>> 3) \* 2u/>> 2) * 2u/
 * @mutant s/record + 6u, 0u/record + 6u, 1u/
 * @mutant s/sor1_w16(record, 0u);$/;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_cycles_start();
    return true;
}

SOR1_PARITY_ENTRY(0x01119Eu, call, "sor1_cycles_start", 0u)
