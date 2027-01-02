/*
 * @try D1.w=0..FFFF/5555 D2.l=E0000000..E0000003
 * @try D2.l=12340002 D3.w=0..3
 * @mutant 0x1FFFu => 0x3FFFu
 * @mutant (uint16_t)(cell + add) => (uint16_t)(cell | add)
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031B32) {
    sor3_map_block(in->a[1], in->a[2], (uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3],
                   (uint16_t)(in->d[2] >> 16));
    return true;
}
