/*
 * @mutant slot < 0xFFEA00u => slot < 0xFFE980u
 * @mutant slot < 0xFFE700u; => slot < 0xFFE600u;
 * @mutant slot < 0xFFF200u => slot < 0xFFF180u
 * @mutant 0x564u => 0x565u
 */
#include "sor3_b007.h"
#include "sor3_spec.h"

SOR3_SPEC(011650) {
    sor3_slots_11650();
    return true;
}
