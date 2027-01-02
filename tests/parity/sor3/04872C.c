/*
 * @try FFFF08.w=0..8/2
 * @mutant offset(4u * => offset(2u *
 * @mutant from + 3 => from + 1
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04872C) {
    (void)in, (void)ref;
    sor3_foe_chosen_04872C();
    return true;
}
