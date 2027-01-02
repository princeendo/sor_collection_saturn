/*
 * @try A0+1E.b=0..FF/FF A0+58.b=0..FF/FF
 * @mutant 0x1F1Fu => 0x1F20u
 * @mutant 0x832Eu => 0x832Fu
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(030BD0) {
    sor3_start_30bd0(in->a[0]);
    return true;
}
