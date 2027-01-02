/*
 * @try D0.l=0..1 FF8819.b=0..1
 * @try D0.l=9..B
 * @try D0.l=F4235..F4237
 * @try D0.l=FFFFFFFF D1.w=8123 FF8819.b=0..80/80
 * @try D0.l=1869F..186A1 D1.w=5FFE
 * @try D0.l=? x8
 * @mutant points > MOST => points > MOST + 1
 * @mutant points >= one => points > one
 * @mutant begun || digit => digit
 * @mutant && sor3_edition != SOR3_JP =>
 * @mutant 0xC000u => 0xC002u
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(003BE8) {
    sor3_points(in->d[0], (uint16_t)in->d[1]);
    return true;
}
