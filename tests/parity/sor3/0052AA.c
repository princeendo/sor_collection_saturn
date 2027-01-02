/*
 * @try FFFB04.w=0..7
 * @mutant << 2 => << 1
 */
#include "sor3_b004.h"
#include "sor3_spec.h"

SOR3_SPEC(0052AA) {
    sor3_bonus_level(in->a[0]);
    return true;
}
