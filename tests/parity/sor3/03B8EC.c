/*
 * @try FF88A4.l=100..101 FF8898.l=0..FFFF0000/FFFF0000
 * @try FF88A4.l=80000000 FF8898.l=10001
 * @mutant 0xFF8E80 => 0xFF8E60
 * @mutant - sor3_r32(0xFF8898) => + sor3_r32(0xFF8898)
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03B8EC) {
    (void)in, (void)ref;
    sor3_layers_back_03B8EC();
    return true;
}
