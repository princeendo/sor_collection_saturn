/*
 * @try FF8841.b=0..3 FF889C.l=FFFF0000..FFFF8000/8000 FF8894.l=18000
 * @try FF8841.b=0..3 FF889C.l=0..10000/8000 FF8894.l=18000
 * @try FF8841.b=0..3 FF888C.l=FFFF0000..FFFF8000/8000 FF8884.l=18000
 * @try FF8841.b=0..3 FF888C.l=0..10000/8000 FF8884.l=18000
 * @try FF8841.b=0 FF8894.l=12345 FF889C.l=FFFE0000 FF8884.l=12345 FF888C.l=FFFE0000
 * @mutant to & 0xFFFFu => 0u
 * @mutant & 2u => & 1u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03A31C) {
    sor3_planes_sway();
    return true;
}
