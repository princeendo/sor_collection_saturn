/*
 * No route ran it.
 * Only $026E56 leads here (by its table); after it it goes on at $001C44, which sets what it reads.
 * @try from 01A7A0 A0+E.w=0..3
 * @try from 01A7A0 A0+E.w=FFFF
 * @mutant frame(object, 2u) => frame(object, 3u)
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(0276E6) {
    sor3_state2_276e6(in->a[0]);
    return true;
}
