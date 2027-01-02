/*
 * @try A0+1E.b=0 A0+18.w=0..4 A0+16.w=0..2
 * @try A0+1E.b=2 A0+18.w=8000
 * @try A0+1E.b=0 A0+18.w=0 A0+4C.l=FFFF8000 A0+3C.l=5FFF..6001
 * @try A0+1E.b=1..3 A0+6C.b=F..11 A0+E.w=FFFF A0+58.b=FF A0+5A.b=FF A0+6F.b=FF A0+8C.w=1234
 * @try A0+1E.b=1 A0+6C.b=7F..81
 * @try A0+1E.b=1 A0+6C.b=0
 * @mutant step >= 3u => step > 3u
 * @mutant ? 0xFFFF7800u => ? 0xFFFF7900u
 * @mutant : 0x00002000u => : 0x00002100u
 * @mutant == 1u) sor3_w32( => <= 1u) sor3_w32(
 * @mutant height >> 31 != 0u => height >> 30 != 0u
 * @mutant 0x346u => 0x347u
 * @mutant 0x8Cu, 0u => 0x8Cu, 1u
 * @mutant 0x6Fu, 0u => 0x6Fu, 1u
 * @mutant 0x5Au, 0u => 0x5Au, 1u
 * @mutant 0x58u, 0u => 0x58u, 1u
 * @mutant life - 16u => life - 15u
 * @mutant (int8_t)life > 16 => (int8_t)life >= 16
 * @mutant (int8_t)life > 16 => life > 16u
 * @mutant ? 0x0Au : 6u => ? 6u : 0x0Au
 * @mutant show(object, 0x16u) => show(object, 0x14u)
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00C256) {
    sor3_player_00c256(in->a[0]);
    return true;
}
