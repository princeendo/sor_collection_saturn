/*
 * $0178D0 sor1_part_before: the object A0, the one it follows A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 00 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD909 02 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 02 --set8 FFB80A 15 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD909 02 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 FF --set8 FFB80A 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD909 FD --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 FD --set8 FFB80A 14 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD909 02 --setreg A0 FFD900 --setreg A1 FFB800
 * @mutant s/left != 0u ? x - 0x14u/left == 0u ? x - 0x14u/
 * @mutant s/x + 0x14u)/x + 0x15u)/
 * @mutant s/0x14u) + 4u/0x14u) + 3u/
 * @mutant s/frame == 0u ||/frame == 1u ||/
 * @mutant s/frame == 0x15u/frame == 0x14u/
 * @mutant s/0x33u : 0x34u/0x33u : 0x35u/
 * @mutant s/\& 0xFDu) | left/\& 0xFFu) | left/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_part_before(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0178D0u, call, "sor1_part_before", 0u)
