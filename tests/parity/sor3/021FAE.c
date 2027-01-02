/*
 * @try FFF674.w=0..2
 * @try FFF674.w=1200..1202
 * @try FFF674.w=FF00..FF01
 * @try FFF674.w=1280..1281
 * @mutant left == 0u => left == 1u
 * @mutant 0x100u + sound => 0x200u + sound
 */
#include "sor3_b013.h"
#include "sor3_spec.h"

SOR3_SPEC(021FAE) {
    sor3_sound_later_21fae();
    return true;
}
