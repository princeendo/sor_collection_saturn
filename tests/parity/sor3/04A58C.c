/*
 * @try FFF50C.w=0..2 FFF504.w=FFFF
 * @mutant left == 0u => left == 1u
 * @mutant - 1u => - 2u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A58C) {
    (void)in, (void)ref;
    sor3_scene_count_04A58C();
    return true;
}
