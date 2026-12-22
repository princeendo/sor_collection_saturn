/*
 * $004192 sor1_box: the object A0, the words A1, the tables A5 and A6, the box D1.
 *
 * @sweep FFFF00 0 0 --setreg A5 1AB97 --setreg D1 0
 * @mutant s/box \* 5u/box * 4u/
 * @mutant s/size\[2\] \* 2u/size[2]/
 * @mutant s/to + 10u, add_signed(v, size\[4\])/to + 10u, v/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_box(in->a[0], in->a[1], in->a[5], in->a[6], (uint16_t)in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x004192u, call, "sor1_box", 0u)
