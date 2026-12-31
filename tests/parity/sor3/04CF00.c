/*
 * @mutant (void) {} => (void) { sor3_w8(0xFFF705, 0xFFu); }
 */
#include "sor3_b022.h"
#include "sor3_spec.h"

SOR3_SPEC(04CF00) {
    sor3_screen_4cf00();
    return true;
}
