/*
 * @returns C
 * @try FF8816.b=0..1
 * @try FF8816.b=80
 * @mutant == 0u => != 0u
 * @mutant STAGE_WAY, 2u => STAGE_WAY, 1u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049310) {
    (void)in;
    return sor3_list_wait_049310() == sor3_flag(ref, 'C');
}
