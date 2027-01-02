/*
 * @try from 00E080 FFFB0A.w=FFFF FFDFE7.b=FF FFDFE9.b=FF FFDF80.l=? FFDFEA.l=? FFE0E7.b=FF FFE0E9.b=FF FFE080.l=? FFE0EA.l=?
 * @mutant player <= 0xFFE000u => player < 0xFFE000u
 * @mutant 0xE9u => 0xE8u
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(006F26) {
    (void)in, (void)ref;
    sor3_battle_reset();
    return true;
}
