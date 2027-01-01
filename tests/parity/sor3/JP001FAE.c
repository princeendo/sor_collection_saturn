/*
 * @returns A0
 * @try FFFB13.b=0 A0+0.l=? x20
 * @try FFFB13.b=1 A0+0.l=? A2+0.l=1000..1040/2 x8
 * @mutant (held & 0x80u) => (held & 0x40u)
 * @mutant sor3_r8(pad) & 0xDFu => sor3_r8(pad) & 0xDEu
 * @mutant at + 2u => at + 1u
 * @mutant first == second => first != second
 * @mutant << 2 => << 1
 * @mutant (fresh & 0x80u) => (fresh & 0x81u)
 * @mutant (held | 0x20u) & 0xEFu => held
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(JP001FAE) {
    return sor3_jp_pad_read(in->a[0], in->a[1], in->a[2]) == ref->end.a[0];
}
