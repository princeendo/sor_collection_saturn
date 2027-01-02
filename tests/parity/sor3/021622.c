/*
 * @mutant 6u => 7u
 * @mutant object + 0xD0u => object + 0xD1u
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(021622) {
    sor3_wall_first_21622(in->a[0]);
    return true;
}
