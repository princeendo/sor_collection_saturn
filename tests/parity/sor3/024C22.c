/*
 * @try A3+C.w=6 A3+E.w=50..90
 * @returns C
 * @mutant != 6u => != 4u
 * @mutant case 0x8Cu: => 
 */
#include "sor3_b014.h"
#include "sor3_spec.h"

SOR3_SPEC(024C22) {
    return sor3_frame_unlisted(in->a[3]) == sor3_flag(ref, 'C');
}
