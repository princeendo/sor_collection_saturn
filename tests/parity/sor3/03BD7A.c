/*
 * @mutant 0x4131u, 0x1Eu => 0x4131u, 0x1Cu
 * @mutant 0xE4u => 0xE5u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03BD7A) {
    (void)ref;
    sor3_scenery_03BD7A(in->a[2]);
    return true;
}
