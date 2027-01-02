/*
 * @try D0.w=3F..41 FF88CC.l=? FF88D0.l=? x3
 * @mutant i == 32u => i == 31u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031408) {
    sor3_fade_keep((uint16_t)in->d[0]);
    return true;
}
