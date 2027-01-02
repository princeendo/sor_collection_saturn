/*
 * @mutant < 320u => < 318u
 * @mutant 0x8000u => 0x4000u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03B8DC) {
    (void)ref;
    sor3_cells_front_03B8DC(in->a[1]);
    return true;
}
