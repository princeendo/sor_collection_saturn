/*
 * $0097FE sor1_go_to_target: the object A0, the speed D6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D6 500
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 01 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 02 --setreg A0 FFFFD900 --setreg D6 500
 * @sweep FFFF00 0 0 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFD910 00 --set8 FFD911 80 --set8 FFD914 00 --set8 FFD915 20 --set8 FFD909 00 --setreg A0 FFFFD900 --setreg D6 300
 * @mutant s/(object, 0u, speed)/(object, 8u, speed)/
 * @mutant s/(object, 0u, speed)/(object, 0u, 0x400u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_go_to_target(in->a[0], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x0097FEu, call, "sor1_go_to_target", 0u)
