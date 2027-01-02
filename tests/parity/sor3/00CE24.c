/*
 * Callers read: $00CAEE, nothing; D1 is set again or masked before its use in the states after.
 * @try A0+C.w=0..A/2 A0+E.w=FFFE..FFFF A0+D4.b=5
 * @mutant 0x8Cu, 0x40u => 0x8Eu, 0x40u
 * @mutant 0x8Cu, 0x40u => 0x8Cu, 0x38u
 * @mutant sor3_edition != SOR3_JP => sor3_edition == SOR3_JP
 * @mutant 0x68u, 0u => 0x68u, 1u
 * @mutant == 0x0Au => >= 0x08u
 * @mutant 0xFFF0u => 0xFFF1u
 * @mutant 0xC2u, 0u => 0xC2u, 1u
 * @mutant 0xFFFC0000u => 0xFFFD0000u
 * @mutant 0xF00200u, voices => 0xF00201u, voices
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00CE24) {
    sor3_player_00ce24(in->a[0]);
    return true;
}
