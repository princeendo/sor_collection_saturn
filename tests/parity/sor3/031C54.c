/*
 * @mutant ^ 0x0800u => ^ 0x1000u
 * @mutant ^ 0x3Eu => ^ 0x3Cu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031C54) {
    sor3_map_mirror(in->a[1], in->a[2]);
    return true;
}
