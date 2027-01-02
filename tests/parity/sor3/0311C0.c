/*
 * @try D0.w=? D1.l=? D3.w=? x6
 * @try D0.w=FFFF D1.l=FFFFFFFF D3.w=FFFF
 * @mutant to >> 14 => to >> 15
 * @mutant from >>= 1 => from >>= 0
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(0311C0) {
    sor3_dma_queue(in->d[1], (uint16_t)in->d[0], (uint16_t)in->d[3]);
    return true;
}
