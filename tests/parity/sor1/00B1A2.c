/*
 * $00B1A2 sor1_animation_start: the object A0, the table A1, the offset D0. No result.
 *
 * @sweep FFFF00 0 0 --setreg A0 FFFFB900 --setreg A1 0002E44A --setreg D0 0
 * @sweep FFFF00 0 0 --setreg A0 FFFFB900 --setreg A1 0002E8B4 --setreg D0 0
 * @mutant s/0xCu, head\[1\]/0xCu, head[0]/
 * @mutant s/!= 0u ? 2u : 0u/!= 0u ? 0u : 2u/
 * @mutant s/at + 1u + (first/at + (first/
 * @mutant s/0xAu, 0u/0xAu, 1u/
 * @mutant s/3u, box\[1\]/3u, box[0]/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_animation_start(in->a[0], in->a[1], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B1A2u, call, "sor1_animation_start", 0u)
