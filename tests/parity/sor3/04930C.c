/*
 * @returns C
 * @try FFF710.w=44F..451
 * @try FFF710.w=8000
 * @mutant < 0x450u => <= 0x450u
 * @mutant STAGE_WAY, 1u => STAGE_WAY, 2u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04930C) {
    (void)in;
    return sor3_list_wait_04930C() == sor3_flag(ref, 'C');
}
