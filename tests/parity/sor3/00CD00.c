/*
 * An object that holds nobody has 0 in +$70: the original would read the cartridge at $00000C.
 * @try A0+70.w=E100 A0+C.w=0..A/2 FFE10C.w=0..4/2
 * @try A0+70.w=E100 A0+C.w=0..A/2 FFE10C.w=0..4/2 A0+E.w=FFFF
 * @mutant << 3 => << 2
 * @mutant other + 0x0Cu => other + 0x0Eu
 * @mutant frame == 0u => frame == 1u
 * @mutant how + 2 => how + 0
 * @mutant 0xD00200u => 0xD00201u
 * @mutant return 2u => return 1u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00CD00) {
    return sor3_throw_00cd00(in->a[0], in->a[2]) == sor3_spec_dropped();
}
