/*
 * @mutant sor3_w8(WAIT, 0xFFu); =>
 * @mutant do sor_yield_frame(); => do;
 * @mutant sor3_r8(WAIT) != 0u => false
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(0011B8) {
    sor3_wait_frame();
    return true;
}
