/*
 * Callers read: $000DDE, the whole word ($000EB8).
 * @returns D0.w
 * @try FFFB13.b!=0 D0.w=? x8
 * @try FFFB13.b=0 D0.w=? x8
 * @try FFFB13.b!=0 D0.w=? A2+0.l=6 x8
 * @mutant at + 2u => at + 1u
 * @mutant sor3_data(at, 1u) => sor3_data(at + 1u, 1u)
 * @mutant & 0x80u => & 0x40u
 * @mutant return (uint8_t)~ => return (uint16_t)~
 * @mutant == 0u) return up; => == 0u) return (uint8_t)up;
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(000F06) {
    return sor3_pad_demo((uint16_t)in->d[0], in->a[2]) == (uint16_t)ref->end.d[0];
}
