/*
 * No route ran it. Callers read: $0008C6, nothing. Its four lists in the USA and Europe, Japan's one.
 * @try from 0004A2 A6.l=5A2
 * @try from 0004A2 A6.l=69A
 * @try from 0004A2 A6.l=792
 * @try from JP001DCE A6.l=538
 * @mutant head + 6 => head + 4
 * @mutant head + 4 => head + 6
 * @mutant list + 8u => list + 6u
 * @mutant 0x8000u => 0u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(000900) {
    (void)sor3_cells_listed_000900(in->a[6]);
    return true;
}
