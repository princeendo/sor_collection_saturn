/*
 * No guard for an empty +$60, as in the original: $020E76 sets it together with the state.
 * @try A0+60.w=DF00 FFDF6D.b=0..1
 * @try A0+60.w=E200 FFE26D.b=80
 * @mutant other + 0x6Du) != 0u => other + 0x6Du) == 1u
 * @mutant sor3_w8(object + 0x59u, 0u); =>
 */
#include "sor3_b029.h"
#include "sor3_spec.h"

SOR3_SPEC(020CEA) {
    sor3_spark_at_20cea(in->a[0]);
    return true;
}
