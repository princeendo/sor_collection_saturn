/*
 * @try A0+40.w=100 D4.l=F71234..1091234/10000 A0+44.w=B0 D5.l=B01234
 * @try A0+40.w=100 D4.l=1018000 A0+44.w=BC D5.l=B38000..C58000/10000
 * @try A0+40.w=100 D4.l=100FFFF A0+44.w=C6 D5.l=BD8000..CF8000/10000
 * @try A0+40.w=8000 D4.l=1 A0+44.w=8000 D5.l=80000000
 * @try A0+40.w=8000 D4.l=80000000 A0+44.w=8000 D5.l=1..80000001/80000000
 * @mutant (uint16_t)(x >> 16)) >= 8u => (uint16_t)(x >> 16)) > 8u
 * @mutant (uint16_t)(y >> 16)) >= 8u => (uint16_t)(y >> 16)) >= 9u
 * @mutant < 0xC0u => <= 0xC0u
 * @mutant 16u << 10 => 0xC000u
 */
#include "sor3_b012.h"
#include "sor3_spec.h"

SOR3_SPEC(020150) {
    return sor3_foe_arrived_20150(in->a[0], in->d[4], in->d[5]) == sor3_spec_dropped();
}
