/*
 * @try FF8858.w=0..9
 * @mutant offset(4u * => offset(2u *
 * @mutant place + 2 => place
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(048576) {
    (void)in, (void)ref;
    sor3_level_chosen_048576();
    return true;
}
