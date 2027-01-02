/*
 * @try FFFF30.w=0..3 FFFF2C.w=4..6 D1.w=0..2000/2000
 * @mutant 0x86C1u => 0x86C0u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04B182) {
    (void)ref;
    sor3_option_number_04B182((uint16_t)in->d[1]);
    return true;
}
