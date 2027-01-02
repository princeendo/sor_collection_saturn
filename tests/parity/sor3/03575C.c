/*
 * @mutant 4u * 144u => 4u * 143u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(03575C) {
    sor3_lines_3575c();
    return true;
}
