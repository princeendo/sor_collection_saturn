/*
 * Callers read: $00CAEE, nothing; D1 is set again or masked before its use in the states after.
 * @try A0+C.w=0..A/2 A0+E.w=FFFE..FFFF
 * @mutant 0x8Au => 0x8Cu
 * @mutant 0x28u => 0x26u
 * @mutant 0xFFFCu => 0xFFFBu
 * @mutant 5u << 16 => 4u << 16
 * @mutant 0x9Cu, 0u => 0x9Cu, 1u
 * @mutant 0x9Eu, 0x10u => 0x9Eu, 0x11u
 * @mutant 0x9Fu, 0u => 0x9Fu, 1u
 * @mutant 0xF00200u, SOR3_ED(k => 0xF00201u, SOR3_ED(k
 * @mutant + 0x0Cu) >> 1 => + 0x0Cu) >> 2
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00CDD0) {
    sor3_player_00cdd0(in->a[0]);
    return true;
}
