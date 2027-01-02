/*
 * @try FFE100.w=1 FFE10C.w=? FFE11E.w=? FFE158.b=? FFE15E.l=? FFE200.w=0
 * @try FFE600.w=8000 FFE60C.w=? FFE61E.w=? FFE658.b=? FFE65E.l=? FFE500.w=0
 * @mutant < 0xFFE700 => < 0xFFE600
 * @mutant 0xFFFFu => 0u
 * @mutant == 0u) continue => == 1u) continue
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049A16) {
    (void)in, (void)ref;
    sor3_foes_clear_049A16();
    return true;
}
