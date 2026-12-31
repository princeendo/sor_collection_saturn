/*
 * @try A0+68.w=0..2
 * @mutant left != 0u => left != 1u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(027D92) {
    sor3_wait_away(in->a[0]);
    return true;
}
