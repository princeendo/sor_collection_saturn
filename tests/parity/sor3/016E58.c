/*
 * Callers read: $0140D8 to $014198, seven states of the kinds' handler, nothing. No route ran it.
 * @try from 01661A A0+C3.b=5 FFF500.b=0 FFFAA0.l=12345678 FFFABE.w=ABC
 * @mutant 0xFFF500, 1u => 0xFFF500, 2u
 */
#include "sor3_b027.h"
#include "sor3_spec.h"

SOR3_SPEC(016E58) {
    sor3_foe_colours_16e58(in->a[0]);
    return true;
}
