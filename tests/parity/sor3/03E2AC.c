/*
 * @mutant 0x70u => 0x74u
 * @mutant 0x90u => 0x91u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03E2AC) {
    (void)ref;
    sor3_scenery_03E2AC(in->a[0]);
    return true;
}
