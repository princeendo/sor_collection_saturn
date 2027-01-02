/*
 * @mutant 0x1Cu => 0x14u
 * @mutant 0x86u => 0x87u
 */
#include "sor3_b020.h"
#include "sor3_spec.h"

SOR3_SPEC(041B08) {
    (void)ref;
    sor3_scenery_041B08(in->a[2]);
    return true;
}
