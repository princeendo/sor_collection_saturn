/*
 * @try A0+F.b=0..1
 * @mutant 8u * box => 4u * box
 * @mutant (left + => (far +
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0242E6) {
    sor3_object_box(in->a[0]);
    return true;
}
