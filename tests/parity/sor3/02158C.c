/*
 * @returns C D1.w
 * @try FFFB04.w=0..7 FFFB02.w=0..1 D4.w=A0
 * @try FFFB04.w=0..7 FFFB02.w=0 D4.w=DF..E1
 * @try FFFB04.w=0 FFFB02.w=0 D4.w=80..BF/2
 * @try FFFB04.w=0 FFFB02.w=0 D4.w=81..BF/2
 * @try FFFB04.w=0..3 FFFB02.w=0 D4.w=7FFF..8001
 * @mutant y < (int16_t)*border => y <= (int16_t)*border
 * @mutant y > FLOOR_END => y >= FLOOR_END
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(02158C) {
    uint16_t border;
    const bool off = sor3_off_floor_2158c((uint16_t)in->d[4], &border);
    return off == sor3_flag(ref, 'C') && border == (uint16_t)ref->end.d[1];
}
