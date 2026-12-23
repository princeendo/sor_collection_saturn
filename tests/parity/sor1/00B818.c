/*
 * $00B818 sor1_objects_clear: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFCC7C 01 --set8 FFCC7D 01 --set8 FFCC7E 01 --set8 FFCC7F 01 --set8 FFCC80 02 --set8 FFB7FE 03 --set8 FFB7FF 03
 * @mutant s/ct < 0x/ct <= 0x/
 * @mutant s/ct += 0x80u) sor1/ct += 0x81u) sor1/
 * @mutant s/ = 0xFFB800u; o/ = 0xFFB802u; o/
 * @mutant s/ < 0xFFCC80u; o/ < 0xFFCC82u; o/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_objects_clear();
    return true;
}

SOR1_PARITY_ENTRY(0x00B818u, call, "sor1_objects_clear", 0u)
