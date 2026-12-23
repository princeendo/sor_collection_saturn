/*
 * $000200 sor1_reset: two NOPs, then a branch to $000208, whose spec says why no replay can check
 * it. The reset vector is $000208 itself. Only game code that finds no free object, or an object it
 * does not expect, jumps here, and no route does: the native run checks the reset, not the jumps.
 *
 * @whole-game
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_reset();
    return true;
}

SOR1_PARITY_ENTRY(0x000200u, call, "sor1_reset", 0u)
