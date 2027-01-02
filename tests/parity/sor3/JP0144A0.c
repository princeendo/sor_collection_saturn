/*
 * Callers read: $01373A and JP $013592, nothing: what follows in both sets D0, D1, D5 and the rest anew.
 * @try FFF606.w=0..2
 * @try FFF606.w=50
 * @fixed 001ACE more than 80 sprites, which the run gives, no list stops: they run over this count, which the C reads again
 * @mutant 0xFFFFED80u => 0xFFFFED00u
 * @mutant end + 4u => end + 2u
 */
#include "sor3_b026.h"
#include "sor3_spec.h"

SOR3_SPEC(JP0144A0) {
    sor3_jp_objects_144a0();
    return true;
}
