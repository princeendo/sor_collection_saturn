/*
 * @try FFDF00.w=57..58 FFE000.w=57..58 A0+40.w=100 A0+44.w=100 FFDF40.w=FF..101 FFDF44.w=FE FFE040.w=F8 FFE044.w=F8
 * @try FFDF00.w=2 FFE000.w=2 A0+40.w=100 A0+44.w=100 FFDF40.w=110 FFDF44.w=F0 FFE040.w=F0 FFE044.w=10F..111
 * @try FFDF00.w=8000 FFE000.w=2 A0+40.w=100 A0+44.w=100 FFE040.w=FF..101 FFE044.w=FF..101
 * @try FFDF00.w=2 FFE000.w=58 A0+40.w=100 A0+44.w=100 FFDF40.w=FF..101 FFDF44.w=FF..101
 * @try FFDF00.w=2 FFE000.w=58 A0+40.w=100 A0+44.w=100 FFDF40.w=FFF0 FFDF44.w=8000 A0+70.l=80000000 A0+74.l=12345
 * @try FFDF00.w=2 FFE000.w=2 A0+40.w=0 A0+44.w=0 FFDF40.w=4000 FFDF44.w=3FFF..4001 FFE040.w=10 FFE044.w=10
 * @try FFDF00.w=2 FFE000.w=2 A0+40.w=0 A0+44.w=0 FFDF40.w=8000 FFDF44.w=0 FFE040.w=10 FFE044.w=0
 * @try FFDF00.w=2 FFE000.w=58 A0+40.w=100 A0+44.w=100 FFDF40.w=120 FFDF44.w=120 A0+70.l=0
 * @mutant first) < 0x58u => first) <= 0x58u
 * @mutant second) < 0x58u => second) <= 0x58u
 * @mutant y) < distance => y) <= distance
 * @mutant > (int16_t)(uint16_t)there => < (int16_t)(uint16_t)there
 * @mutant speed_x != 0u && => speed_x != 0u ||
 * @mutant slanted = sor3_r32(object + 0x74u) => slanted = sor3_r32(object + 0x70u)
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03ED08) {
    (void)ref;
    sor3_to_player_03ED08(in->a[0]);
    return true;
}
