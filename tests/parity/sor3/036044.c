/*
 * @mutant y < 5u => y < 4u
 */
#include "sor3_b018.h"
#include "sor3_spec.h"

SOR3_SPEC(036044) {
    sor3_cells_36044(in->a[1], in->d[0]);
    return true;
}
