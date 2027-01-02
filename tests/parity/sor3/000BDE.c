/*
 * @mutant 0x74000003u => 0x70000003u
 */
#include "sor3_b001.h"
#include "sor3_spec.h"

SOR3_SPEC(000BDE) {
    sor3_vscroll_zero();
    return true;
}
