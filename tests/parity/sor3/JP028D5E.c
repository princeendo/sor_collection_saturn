/*
 * No route ran it.
 * Only JP $028B5A calls it; it reads the carry and nothing else.
 * @returns C
 * @try from 01A7A0 A0+40.w=100 FFF710.w=6..11 FF88DC.l=?
 * @try from 01A7A0 A0+40.w=0 FFF710.w=1..3
 * @try from 01A7A0 A0+40.w=8000 FFF710.w=0..1
 * @mutant x > 0xF8 => x >= 0xF8
 * @mutant x < 0xF0 => x <= 0xF0
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(JP028D5E) {
    return sor3_jp_edge_speed(in->a[0]) == sor3_flag(ref, 'C');
}
