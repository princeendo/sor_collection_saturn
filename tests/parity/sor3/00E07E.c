/*
 * @mutant sor3_stage_e07e(void) {} => sor3_stage_e07e(void) { sor3_w16(0xFFDF00, 1u); }
 */
#include "sor3_b005.h"
#include "sor3_spec.h"

SOR3_SPEC(00E07E) {
    (void)in, (void)ref;
    sor3_stage_e07e();
    return true;
}
