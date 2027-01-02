/*
 * No capture; its only caller ($03BE68) sets every register anew after it.
 *
 * @try from 03E2AC FFEBC0.w=? FFEBC4.w=5..B x2
 * @mutant - 10u) => - 9u)
 * @mutant 0xFF81u => 0xFF80u
 * @mutant 0x14u => 0x1Cu
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03E16E) {
    (void)ref;
    sor3_scenery_03E16E(in->a[0]);
    return true;
}
