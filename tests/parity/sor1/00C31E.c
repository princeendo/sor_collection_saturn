/*
 * $00C31E sor1_make_82: the value D7; the object A1.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 01 --set8 FFB980 01 --set8 FFBA00 00 --setreg D7 5
 * @mutant s/object, 0x82u/object, 0x83u/
 * @mutant s/0x59u, value/0x59u, 1u/
 * @mutant s/0x6Cu);/0x6Du);/
 * @mutant s/find(1u, 0u/find(1u, 1u/
 * @mutant s/find(1u, 0u/find(2u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_make_82((uint8_t)in->d[7]) & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x00C31Eu, call, "sor1_make_82", 0u)
