/*
 * @try FFFB13.b!=0 D0.b=? x8
 * @mutant at + 2u => at + 1u
 * @mutant & 0x80u => & 0x40u
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000F06) {
    return sor3_pad_demo((uint8_t)in->d[0], in->a[2]) == (uint8_t)ref->end.d[0];
}
