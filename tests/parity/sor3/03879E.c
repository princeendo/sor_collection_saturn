/*
 * @try A0+1E.b=0..FF/FF A0+5A.b=0..FF/FF
 * @mutant 3u << 15 => 3u << 14
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(03879E) {
    sor3_thing_3879e(in->a[0]);
    return true;
}
