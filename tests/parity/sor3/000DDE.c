/*
 * Callers read: $000D96 sets every register anew before it calls again.
 * @pad6
 * @try A1+0.b=0..3/3 FFFB13.b=0 A3+0.b=? A3+2.w=? A4+0.w=? x20
 * @try A1+0.b=3 FFFB13.b=0..1 FFF608.w=0..1 D1.w=0..2/2 A1+4.w=? x20
 * @try A1+0.b=0 FFFB13.b=1 A3+0.b=? A3+2.w=? A4+0.w=? x20
 * @mutant sor3_w8(record + 1u, step[1]) => sor3_w8(record + 1u, step[0])
 * @mutant at + 2u) => at + 1u)
 * @mutant record += 2u => record += 0u
 * @mutant != (uint32_t)( => == (uint32_t)(
 * @mutant record + 4u, 0u => record + 2u, 0u
 * @mutant 0xA10003u + => 0xA10005u +
 * @mutant kind == NO_PAD) sor3_w8(pad + 2u, sor3_r8(pad + 2u) | 0x10u => kind == NO_PAD) sor3_w8(pad + 2u, sor3_r8(pad + 2u) | 0x20u
 * @mutant kind == THREE) sor3_w16(pad + 2u => kind == THREE) sor3_w8(pad + 2u
 * @mutant up >> 12 => up >> 8
 * @mutant & 0xEFu) | 0x20u => & 0xFFu) | 0x20u
 * @mutant high == 0x70u => high == 0x71u
 * @mutant low == 0x3Fu => low == 0x3Eu
 * @mutant sor3_w16(gone, 0u) => sor3_w8(gone, 0u)
 * @mutant if (second != (high << 8 | low)) return NO_PAD; =>
 * @mutant (high & 0x3Fu) => (high & 0x1Fu)
 * @mutant (low & 0x30u) << 2 => (low & 0x10u) << 2
 * @mutant (third & 0x0Fu) != 0u => (third & 0x07u) != 0u
 * @mutant fourth >> 8 & 0x0Fu => fourth >> 8 & 0x07u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(000DDE) {
    sor3_pad_read_000dde(in->a[3], in->a[1], in->a[2], in->a[4], (uint16_t)in->d[1]);
    return true;
}
