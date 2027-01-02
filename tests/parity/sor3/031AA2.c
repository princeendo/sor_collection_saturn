/*
 * @mutant at += 0x20u => at += 0x10u
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031AA2) {
    sor3_rows_same();
    return true;
}
