/*
 * @returns Z
 * @try A1+0.w=5..B A1+6F.b=0 A1+4C.l=FFFF
 * @try A1+0.w=6 A1+6F.b=3..5 A1+4C.w=0..1
 * @try A1+0.w=A A1+6F.b=FB A1+4C.w=0..8000/8000
 * @try A1+0.w=106 A1+6F.b=0 A1+4C.w=0
 * @mutant state != 0x0Au => state != 0x08u
 * @mutant & 4u) == 0u => & 1u) == 0u
 * @mutant player + 0x4Cu => player + 0x4Eu
 */
#include "sor3_b009.h"
#include "sor3_spec.h"

SOR3_SPEC(016026) {
    return sor3_player_down_16026(in->a[1]) == sor3_flag(ref, 'Z');
}
