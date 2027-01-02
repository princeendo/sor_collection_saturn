/*
 * @try A0+C.w=0..60/2
 * @try A0+C.w=4F
 * @mutant kind == 0x18u || =>
 * @mutant kind > 0x4Eu => kind > 0x4Cu
 * @mutant SOR3_ED(k_voice) | => 0x00FF0200u |
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(023A54) {
    sor3_hit_voice(in->a[0]);
    return true;
}
