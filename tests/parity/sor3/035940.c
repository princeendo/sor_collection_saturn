/*
 * @mutant y < 25u => y < 24u
 */
#include "sor3_b017.h"
#include "sor3_spec.h"

SOR3_SPEC(035940) {
    sor3_cells_35940();
    return true;
}
