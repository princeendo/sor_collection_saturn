/*
 * No capture; all six callers ($04394C to $043C94) go on to $001C44 with their object in A0.
 *
 * @try from 0409D4 FF88A4.w=? x4
 * @mutant 18u => 17u
 * @mutant 0x20u => 0x1Eu
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(043D60) {
    (void)in, (void)ref;
    sor3_layer_043D60();
    return true;
}
