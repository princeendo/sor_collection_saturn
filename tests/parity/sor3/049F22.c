/*
 * @mutant i < size => i < size - 2u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049F22) {
    (void)ref;
    sor3_colours_copy_049F22(in->a[5], in->a[6], 64u);
    return true;
}
