/*
 * @mutant 0xFF9200 => 0xFF91FC
 */
#include "sor3_b016.h"
#include "sor3_spec.h"

SOR3_SPEC(031AD8) {
    sor3_columns_same();
    return true;
}
