/*
 * @try FFFF0A.w=0..8 D1.w=0..2000/2000
 * @try FFFF0A.w=8000 D1.w=8000
 * @mutant 0x86C0u => 0x86C1u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04AD08) {
    (void)ref;
    sor3_option_number_04AD08((uint16_t)in->d[1]);
    return true;
}
