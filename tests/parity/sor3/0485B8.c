/*
 * @mutant 0x10u => 0x11u
 * @mutant 0x1Cu => 0x14u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(0485B8) {
    (void)ref;
    sor3_screen_object_0485B8(in->a[1]);
    return true;
}
