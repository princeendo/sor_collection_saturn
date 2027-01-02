/*
 * No route ran it. Its caller $0276FA (by its table of states) reads nothing of it.
 * @try from 02777A A0+58.b=FF A0+1E.b=FF
 * @try from 02777A A0+C.w=20
 * @mutant sor3_part_end_23328(object); => (void)object;
 */
#include "sor3_b031.h"
#include "sor3_spec.h"

SOR3_SPEC(027C88) {
    sor3_part_end_27c88(in->a[0]);
    return true;
}
