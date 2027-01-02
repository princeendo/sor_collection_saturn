/*
 * Callers read: $024A4A, its one caller, sets D0 and A3 anew.
 * @try A0+5E.w=0 A0+60.w=0..DF00/DF00 FFDF0E.w=4A
 * @try A0+5E.w=DF00 A0+60.w=E000 FFDF0E.w=49..4B FFE00E.w=5C FFDF0C.w=0 FFE00C.w=2
 * @try A0+5E.w=E100 A0+60.w=E000 FFE00E.w=5C FFE00C.w=4
 * @mutant first != 0u && => first == 0u &&
 * @mutant (first)) return; => (first)) {}
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(011302) {
    sor3_points_struck_11302(in->a[0]);
    return true;
}
