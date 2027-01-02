/*
 * @try A0+1E.b=FF A0+58.b=FF A0+5B.b=FF
 * @mutant 0x58u => 0x59u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011DEA) {
    sor3_thing_free_11dea(in->a[0]);
    return true;
}
