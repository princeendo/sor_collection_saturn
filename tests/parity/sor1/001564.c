/*
 * $001564 sor1_menu_cursor: no arguments, no result.
 *
 * @sweep FFFC05 0 0 --set8 FFFC05 01
 * @sweep FFFC05 0 0 --set8 FFFC05 02
 * @sweep FFFC05 0 0 --set8 FFFC05 02 --set8 FFFA09 01 --set8 FFB841 00
 * @sweep FFFC05 0 0 --set8 FFFC05 01 --set8 FFFA09 01 --set8 FFB841 02
 * @sweep FFFC05 0 0 --set8 FFFC05 01 --set8 FFB841 00
 * @sweep FFFC05 0 0 --set8 FFFC05 02 --set8 FFB841 02
 * @sweep FFB80D 0 0 --set8 FFB80D 01 --set8 FFB80A 01
 * @sweep FFFC05 0 0 --set8 FFFC05 02 --set8 FFB841 01
 * @mutant s/== 0u ? 2u : (uint16_t)/== 0u ? 1u : (uint16_t)/
 * @mutant s/choice >= 2u ? 0u/choice >= 1u ? 0u/
 * @mutant s/0x42u, choice/0x42u, 0u/
 * @mutant s/frame + 1u >= 2u/frame + 1u >= 3u/
 * @mutant s/0x00F0u/0x00E0u/
 * @mutant s/0x001630u/0x00162Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_menu_cursor();
    return true;
}

SOR1_PARITY_ENTRY(0x001564u, call, "sor1_menu_cursor", 0u)
