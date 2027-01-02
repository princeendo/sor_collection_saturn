/*
 * @mutant + 8u => + 6u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049FA4) {
    (void)ref;
    sor3_text_next_049FA4(in->a[0]);
    return true;
}
