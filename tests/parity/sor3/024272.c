/*
 * It leaves D2, D3 and D4 behind for the next object of the loops at $001A46, $011630, $02203A, $022076,
 * $0220F2 and $02212C. $02F5C0 and $02F5C8 read D2 and D3 there after $0228B2 (row $02F47A), which has
 * set them if it found somebody, and only then are they read.
 * @try A0+0.w=0..2 A0+33.b=0
 * @try A0+33.b=1..8 A0+F.b=0..1
 * @try A0+33.b=1 A0+2.w=8000 A0+6.w=7FFF A0+F.b=FE..FF
 * @mutant 8u * blow => 4u * blow
 * @mutant 4u : 0u => 0u : 4u
 * @mutant (left + (uint32_t)(int8_t)box[1]) => (left + box[1])
 * @mutant (far + (uint32_t)(int8_t)box[3]) => (left + (uint32_t)(int8_t)box[3])
 * @mutant sor3_r16(object) == 0u => false
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(024272) {
    sor3_object_boxes_24272(in->a[0]);
    return true;
}
