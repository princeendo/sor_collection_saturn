/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0x1Eu); => 0x1Cu);
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(035996) {
    sor3_thing_35996(in->a[0]);
    return true;
}
