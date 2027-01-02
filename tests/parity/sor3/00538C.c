/*
 * @try FFFB04.w=0..7 FFDFCC.w=5 FFE0CC.w=4..6
 * @try FFFB04.w=1 FFDFCC.w=8000 FFE0CC.w=7FFF..8001
 * @mutant first < second => (int16_t)first < (int16_t)second
 * @mutant first > second => first >= second
 * @mutant 0xFFFB04) << 2 => 0xFFFB04) << 1
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00538C) {
    (void)in, (void)ref;
    sor3_clear_bonus();
    return true;
}
