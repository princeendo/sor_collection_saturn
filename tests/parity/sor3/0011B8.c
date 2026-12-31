/*
 * @unreached 0011C4>0011C0 the harness ends a wait at its first look at the flag
 * @mutant sor3_w8(WAIT, 0xFFu); =>
 * @mutant do sor_yield_frame(); => do;
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(0011B8) {
    sor3_wait_frame();
    return true;
}
