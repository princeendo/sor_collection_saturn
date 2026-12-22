/*
 * $00982C sor1_speed_to: to (D0, D1) from (D4, D5) at D6; the speeds D0 (X) and D1.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 400
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 40 --setreg D1 20 --setreg D4 100 --setreg D5 40 --setreg D6 400
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 40 --setreg D1 60 --setreg D4 60 --setreg D5 20 --setreg D6 400
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 50 --setreg D1 50 --setreg D4 20 --setreg D5 20 --setreg D6 800
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 50 --setreg D1 20 --setreg D4 80 --setreg D5 20 --setreg D6 280
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 50 --setreg D1 20 --setreg D4 50 --setreg D5 60 --setreg D6 280
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 10 --setreg D1 10 --setreg D4 100 --setreg D5 100 --setreg D6 9000
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 2FF
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 2FF
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 300
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 300
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 480
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --setreg D0 100 --setreg D1 40 --setreg D4 40 --setreg D5 20 --setreg D6 480
 * @mutant s/speed >= 0x300u/speed > 0x300u/
 * @mutant s/(speed - 0x100u)/(speed - 0x80u)/
 * @mutant s/sor1_r16(0xFFFFC6u) == 0u \&\& //
 * @mutant s/slope != 0u/slope > 64u/
 * @mutant s/slope \* 4u/slope * 2u/
 * @mutant s/octant \& 4u) != 0u/octant \& 4u) == 0u/
 * @mutant s/octant \& 1u) != 0u ?/octant \& 1u) == 0u ?/
 * @mutant s/octant \& 2u) != 0u ?/octant \& 2u) == 0u ?/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint32_t speed_x, speed_y;
    sor1_speed_to((uint16_t)in->d[0], (uint16_t)in->d[1], (uint16_t)in->d[4], (uint16_t)in->d[5], (uint16_t)in->d[6], &speed_x, &speed_y);
    return speed_x == ref->end.d[0] && speed_y == ref->end.d[1];
}

SOR1_PARITY_ENTRY(0x00982Cu, call, "sor1_speed_to", 0u)
