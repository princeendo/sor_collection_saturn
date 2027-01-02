/*
 * No capture and no caller: the address is a vector's. Nothing but the one write can show.
 *
 * @try from 049318 FFFB00.w=? x4
 * @mutant 0x28u => 0x24u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049A52) {
    (void)in, (void)ref;
    sor3_title_next_049A52();
    return true;
}
