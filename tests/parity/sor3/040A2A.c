/*
 * @try FFFB14.w=0..8/2 FF8850.w=3..4
 * @try FF8850.w=3FF..400
 * @try FF8850.w=FFFF
 * @mutant >> 2) & => >> 3) &
 * @mutant << 2) => << 1)
 * @mutant speeds + 4 => speeds
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(040A2A) {
    (void)ref;
    sor3_scenery_040A2A(in->a[0]);
    return true;
}
