/*
 * $015632 sor1_hurt_thrown: the object A0, the amount D0. No result.
 *
 * @sweep FFFF00 0 0  --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg D0 F
 * @sweep FFFF00 0 0  --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg D0 10
 * @sweep FFFF00 0 0  --set8 32 00 --set8 33 10 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg D0 11
 * @sweep FFFF00 0 0  --set8 32 00 --set8 33 01 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg D0 40
 * @sweep FFFF00 0 0  --set8 32 80 --set8 33 01 --set8 5B 55 --set8 30 12 --set8 31 34 --setreg D0 7FFF
 * @mutant s/left > 0) return false/left >= 0) return false/
 * @mutant s/left > 0) return false/(int16_t)left > 0) return false/
 * @mutant s/object + 0x5Bu, 0u/object + 0x5Bu, 1u/
 * @mutant s/beaten(object, amount, 6u)/beaten(object, amount, 7u)/
 * @mutant s/if (beaten(object, amount, 6u)) sor1_thrown_speed(object)/(void)beaten(object, amount, 6u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_hurt_thrown(in->a[0], (uint16_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x015632u, call, "sor1_hurt_thrown", 0u)
