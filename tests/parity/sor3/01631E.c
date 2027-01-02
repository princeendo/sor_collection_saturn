/*
 * @try D1.w=0..1F
 * @try D1.w=20..3F
 * @try D1.w=40..47 D4.l=F0F0F0F D5.l=30303030
 * @mutant y & 7u => y & 3u
 * @mutant y >> 3 => y >> 4
 * @mutant & keep) | set => | set) & keep
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(01631E) {
    sor3_tiles_row_1631e(in->a[3], (uint16_t)in->d[1], in->d[4], in->d[5]);
    return true;
}
