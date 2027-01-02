/*
 * @mutant colours + i => colours
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(JP04AB68) {
    (void)ref;
    sor3_colours_copy_049F22(in->a[5], in->a[6], 32u);
    return true;
}
