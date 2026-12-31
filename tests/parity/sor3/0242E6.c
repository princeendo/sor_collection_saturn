/*
 * @try A0+F.b=0..1
 * @try A0+C.w=4000..4010/10 A0+32.b=1..3
 * @mutant (uint32_t)(int16_t)(uint16_t)(2u => (uint32_t)(uint16_t)(2u
 * @try A0+32.b=0..FF/5 A0+F.b=0..1
 * @mutant (int8_t)b[1] => b[1]
 * @mutant (int8_t)b[3] => b[3]
 * @mutant 8u * box => 4u * box
 * @mutant (left + => (far +
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0242E6) {
    sor3_object_box(in->a[0]);
    return true;
}
