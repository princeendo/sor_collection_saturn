/*
 * @try D2.w=0..2 D3.w=0..2
 * @mutant y * 0x40u => y * 0x80u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031B86) {
    sor3_map_or(in->a[1], in->a[2], (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return true;
}
