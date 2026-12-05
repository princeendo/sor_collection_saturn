/*
 * $01A94C sor2_off_screen_x: the object in A2. It restores D0; its callers
 * read C alone, which is compared (C set: off the screen's width).
 *
 * @every 3
 * @join-every 1
 * @sweep 20 -2 2 --set8 FFFC22 00 --set8 FFFC23 00 --set8 20 00 --set8 21 00 --max 8
 * @sweep 20 -2 2 --set8 FFFC22 00 --set8 FFFC23 00 --set8 20 01 --set8 21 40 --max 8
 * @sweep FFFC22 -2 2 --set8 FFFC22 7F --set8 FFFC23 FE --set8 20 00 --set8 21 01 --max 8
 * @mutant s/x < 0 ||/x < 1 ||/
 * @mutant s/x > SCREEN_RIGHT/x >= SCREEN_RIGHT/
 * @mutant s/SCREEN_RIGHT = 0x0140;/SCREEN_RIGHT = 0x0150;/
 * @mutant s/const int16_t x = (int16_t)(uint16_t)/const int32_t x = (int32_t)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_off_screen_x(in->a[2]) == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x01A94Cu, call, "sor2_off_screen_x", 2u)
