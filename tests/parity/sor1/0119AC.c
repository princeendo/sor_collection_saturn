/*
 * $0119AC sor1_demo_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF18 00 --set8 FFD100 00 --set8 FFFF1E 01 --set8 FFFF1F 01 --set8 FFFF20 01 --set8 FFFF23 01
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFF18 00 --set8 FFD100 00 --set8 FFFF1E 01 --set8 FFFF1F 01 --set8 FFFF20 01 --set8 FFFF23 01
 * @mutant s/0xFFFF2Au) == 0u) return/0xFFFF2Au) == 9u) return/
 * @mutant s/0x54000003u/0x54200003u/
 * @mutant s/0x3Eu/0x3Fu/
 * @mutant s/0xFFFF1Eu, 0u/0xFFFF1Eu, 1u/
 * @mutant s/0xFFFF1Fu, 2u/0xFFFF1Fu, 1u/
 * @mutant s/0xFFFF20u, 3u/0xFFFF20u, 2u/
 * @mutant s/0xFFFF23u, 3u/0xFFFF23u, 2u/
 * @mutant s/900u/901u/
 * @mutant s/| 3u);/| 1u);/
 * @mutant s/tile \* 32u/tile * 16u/
 * @mutant s/0xFFu) break/0x0Eu) break/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_demo_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0119ACu, call, "sor1_demo_start", 0u)
