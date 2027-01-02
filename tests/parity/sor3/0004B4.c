/*
 * @try A1+0.b=3 A0+0.w=? A1+2.w=? A1+4.w=? FFFB13.b=0..1 x40
 * @mutant sor3_r8(pad) & 0x7Fu => sor3_r8(pad)
 * @mutant sor3_r8(pad + 1u) & 0x7Fu => sor3_r8(pad + 1u)
 * @mutant record + 4u => record + 2u
 * @mutant == BOTH) sor3_w8(pad, => != 0u) sor3_w8(pad,
 * @mutant sor3_r8(0xFFFB13) == 0u => sor3_r8(0xFFFB13) != 0u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(0004B4) {
    sor3_pad6_modes(in->a[0], in->a[1]);
    return true;
}
