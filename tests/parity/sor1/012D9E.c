/*
 * $012D9E sor1_text_time: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF44 80 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFF44 7F --setreg A0 FFD900
 * @mutant s/0x80u) != 0u ? 0xB4u/0x80u) == 0u ? 0xB4u/
 * @mutant s/: 0x5Au/: 0x5Bu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_text_time(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x012D9Eu, call, "sor1_text_time", 0u)
