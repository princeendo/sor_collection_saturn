/*
 * @mutant >> 3 => >> 4
 * @mutant & 0x0EEEu => 
 * @mutant colour >> 12 => colour >> 11
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(001180) {
    return sor3_colours(in->a[6]) == ref->end.a[6];
}
