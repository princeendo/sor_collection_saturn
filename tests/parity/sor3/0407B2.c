/*
 * @mutant 0x1Au => 0x1Eu
 * @mutant 0x90u => 0x91u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(0407B2) {
    (void)ref;
    sor3_scenery_0407B2(in->a[0]);
    return true;
}
