/*
 * @try FF8900.l=0
 * @try FF8900.l=10000 FF890E.l=1 FF891C.l=0
 * @mutant at += 14u => at += 16u
 * @mutant sor3_w32(at, 0u); =>
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031222) {
    sor3_dma_flush();
    return true;
}
