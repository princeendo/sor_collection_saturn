/*
 * @returns Z
 * @try FFF705.b=7F..80
 * @mutant & 0x80u => & 0xC0u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(04A16E) {
    (void)in;
    return sor3_scene_skip_04A16E() == !sor3_flag(ref, 'Z');
}
