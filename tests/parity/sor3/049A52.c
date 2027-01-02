/*
 * No capture. The only caller is the main loop ($000206), which waits for the next frame after it and reads
 * no register of it.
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
