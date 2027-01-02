/*
 * @try FF8815.b=0..1 FF8888.l=? x2
 * @mutant i < 36u => i < 35u
 * @mutant i & 2u => i & 1u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(036E8E) {
    sor3_lines_apart();
    return true;
}
