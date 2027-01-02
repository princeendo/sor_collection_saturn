/*
 * Callers read: $004FA8, the carry; A0 stays. A2 is set again by the search before $02F5B6.
 * @returns C
 * @unreached 00521E>005246 D0 was looked at just before at $0051BE and is not 0
 * @try A0+40.l=0..C8/64 A0+44.l=0..C8/64 A0+48.l=0..C8/C8 FFF609.b=0..1
 * @try A0+40.l=0 A0+44.l=0 A0+48.l=C7..C9 FFF609.b=0 FFFB04.w=2 A0+6C.b=0..1
 * @try A0+40.l=0 A0+44.l=0 A0+48.l=18F..191 FFF609.b=0 FFFB04.w=3 A0+6C.b=0..2
 * @try A0+40.l=0 A0+44.l=0 A0+48.l=80000000 FFF609.b=2 FFFB04.w=8000 A0+6C.b=80
 * @try A0+40.l=0 A0+44.l=0 A0+48.l=1000 FFF609.b=0 FFFB04.w=1..4 A0+6C.b=0..1
 * @try A0+40.l=0 A0+44.l=0 FFDF48.l=0 FFE048.l=0 FFF516.b=1..3 A0+4C.l=0..64/64 FFF609.b=0..1
 * @try A0+40.l=0 A0+44.l=0 FFDF48.l=0 FFE048.l=0 FFF516.b=4 A0+4C.l=1234
 * @try A0.l=FFFFDF00 FFDF40.l=0 FFDF44.l=0 FFDF48.l=0 FFE048.l=0..1 FFF516.b=3 FFDF4C.l=0
 * @try A0.l=FFFFE000 FFE040.l=0 FFE044.l=0 FFE048.l=0 FFDF48.l=0..1 FFF516.b=3 FFE04C.l=0
 * @mutant > 2u ? 200u : 100u => >= 2u ? 200u : 100u
 * @mutant left <= 2u * step => left < 2u * step
 * @mutant step >>= 1 => step >>= 2
 * @mutant (uint8_t)(life - 1u) => (uint8_t)(life - 2u)
 * @mutant last && life == 0u => life == 0u
 * @mutant life == 0u => life <= 1u
 * @mutant sor3_r32(0xFFDF48) + sor3_r32(0xFFE048) => sor3_r32(0xFFDF48)
 * @mutant 0xFFE048) => 0xFFDF48)
 * @mutant != 3u => < 3u
 * @mutant - 100u => - 101u
 * @mutant earn(player, 100u) => earn(player, 101u)
 * @mutant == 0u) sor3_sound_queue => != 0u) sor3_sound_queue
 * @mutant 0x86u) | 1u => 0x86u) | 2u
 */
#include "sor3_b024.h"
#include "sor3_spec.h"

SOR3_SPEC(00514A) {
    return sor3_bonus_step_00514a(in->a[0]) == sor3_flag(ref, 'C');
}
