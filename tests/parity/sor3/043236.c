/*
 * @mutant 11u, 9u => 11u, 8u
 * @mutant 11u, 7u => 10u, 7u
 * @mutant += 0x40u => += 0x42u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(043236) {
    (void)in, (void)ref;
    sor3_cells_front_043236();
    return true;
}
