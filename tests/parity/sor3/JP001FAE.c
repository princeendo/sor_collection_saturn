/*
 * @returns A0
 * @mutant (held & 0x80u) => (held & 0x40u)
 * @mutant at + 2u => at + 1u
 * @mutant first == second => first != second
 * @mutant << 2 => << 1
 * @mutant (held | 0x20u) & 0xEFu => held
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(JP001FAE) {
    return sor3_jp_pad_read(in->a[0], in->a[1], in->a[2]) == ref->end.a[0];
}
