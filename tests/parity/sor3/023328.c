/*
 * @try FFF55C.b=0..1
 * @mutant - 1u => - 2u
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(023328) {
    sor3_part_end_23328(in->a[0]);
    return true;
}
