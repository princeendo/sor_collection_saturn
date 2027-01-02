/*
 * @try A0+C.w=56..66/2
 * @try A0+C.w=8058
 * @mutant 0xD00221u => 0xD00231u
 * @mutant case 0x64u: =>
 * @mutant case 0x5Eu: =>
 */
#include "sor3_b030.h"
#include "sor3_spec.h"

SOR3_SPEC(025148) {
    sor3_thing_cry_25148(in->a[0]);
    return true;
}
