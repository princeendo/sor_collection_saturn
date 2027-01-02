/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 0xBCu => 0xBDu
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03706E) {
    sor3_thing_3706e(in->a[0]);
    return true;
}
