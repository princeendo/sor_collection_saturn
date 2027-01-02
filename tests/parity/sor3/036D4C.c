/*
 * @mutant i < 0x400u => i < 0x3FCu
 * @mutant 0, 0x400u => 0, 0x3FCu
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(036D4C) {
    sor3_lines_clear();
    return true;
}
