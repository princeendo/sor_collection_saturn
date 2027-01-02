/*
 * @mutant (dst + at) => (dst)
 * @mutant code_table(src); =>
 * @mutant (row & 0x70u) => (row & 0x60u)
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(001464) {
    sor3_nemesis(in->a[0], in->a[4]);
    return true;
}
