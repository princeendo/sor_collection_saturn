/*
 * @try FF88EE.b=0..1 FFF70C.l=FFFFFFFF
 * @try FF88EE.b=0..1 FFF70C.l=0..1
 * @try FF88EE.b=0 FFF70C.l=7FFFFFFF..80000000
 * @mutant (int32_t)sor3_r32(CAMERA_SPEED) < 0 => sor3_r32(CAMERA_SPEED) != 0u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(0328A2) {
    sor3_no_way_back();
    return true;
}
