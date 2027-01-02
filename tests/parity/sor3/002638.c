/*
 * Callers read: $00251C and $003158, nothing; D0 is masked at $011330, A2 is set by the search before $02F5B6.
 * @try FF886A.w=3F..41 FFF705.b=80 FFF505.b=0..3
 * @try FF886A.w=FFFD..FFFF FFF709.b=80 FFF505.b=0..1
 * @try FF886A.w=FFFE FFF705.b=80 FFF709.b=80 FFDF00.w=2 FFE000.w=2
 * @mutant way != 0xFFFEu => way < 0xFFFEu
 * @mutant way != 0x40u => way > 0x40u
 * @mutant 0xFFF705u, PLAYER_1 => 0xFFF705u, PLAYER_2
 * @mutant 0xFFF709u, PLAYER_2 => 0xFFF709u, PLAYER_1
 * @mutant !first && => !first ||
 * @mutant paused ^ 1u => paused | 1u
 * @mutant paused & 1u => paused & 2u
 * @mutant ? 2u : 0u => ? 0u : 2u
 */
#include "sor3_b023.h"
#include "sor3_spec.h"

SOR3_SPEC(002638) {
    sor3_pause_002638();
    return true;
}
