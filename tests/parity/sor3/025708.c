/*
 * No route ran it.
 * Only $02566E leads here (by its table); after it it calls $001C44, which sets what it reads.
 * @try from 01A7A0 A0.w+=0
 * @mutant 2u => 4u
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(025708) {
    sor3_state2_25708(in->a[0]);
    return true;
}
