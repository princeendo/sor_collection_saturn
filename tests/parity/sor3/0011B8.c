/*
 * @mutant do sor_yield_frame(); => do;
 */
#include "sor3_b002.h"
#include "sor3_spec.h"

SOR3_SPEC(0011B8) {
    sor3_wait_frame();
    return true;
}
