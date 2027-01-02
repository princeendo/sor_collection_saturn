/*
 * @try D0.w=0..C/C
 * @mutant i < 6u => i < 5u
 */
#include "sor3_b008.h"
#include "sor3_spec.h"

SOR3_SPEC(JP014354) {
    sor3_jp_planes_14354((uint16_t)in->d[0]);
    return true;
}
