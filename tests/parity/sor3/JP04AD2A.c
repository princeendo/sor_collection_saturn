/*
 * @returns Z
 * @try FFF705.b=0..80/80 FFF709.b=0..80/80
 * @try FFF705.b=7F FFF709.b=7F
 * @mutant 0xFFF709 => 0xFFF705
 * @mutant & 0x80u => & 0xFFu
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(JP04AD2A) {
    (void)in;
    return sor3_scene_skip_jp04AD2A() == !sor3_flag(ref, 'Z');
}
