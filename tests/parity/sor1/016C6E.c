/*
 * $016C6E sor1_part_follow: the object A0, the one it follows A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 02 --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 03 --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 02 --set8 FFB80A 03 --set8 FFB80D 02 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 02 --set8 FFB80A 04 --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 05 --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 0B --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 0C --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 0C --set8 FFB80D 02 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 02 --set8 FFB80A 0D --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFB809 00 --set8 FFB80A 0E --set8 FFB80D 01 --set8 FFB810 01 --set8 FFB811 23 --set8 FFB814 00 --set8 FFB815 34 --set8 FFB818 00 --set8 FFB819 56 --set8 FFD901 01 --set8 FFD909 00 --setreg A0 FFD900 --setreg A1 FFB800
 * @sweep FFFF00 0 0 --set8 FFD901 00 --set8 FFB80A 0F --setreg A0 FFD900 --setreg A1 FFB800
 * @mutant s/frame == 3u || frame == 4u/frame == 3u || frame == 5u/
 * @mutant s/frame == 0x0Cu || frame == 0x0Du/frame == 0x0Bu || frame == 0x0Du/
 * @mutant s/frame == 0x0Cu || frame == 0x0Du/frame == 0x0Cu || frame == 0x0Eu/
 * @mutant s/0x24u : 0x28u/0x24u : 0x24u/
 * @mutant s/| (~sor1/| (sor1/
 * @mutant s/ | 1u);$/ | 0u);/
 * @mutant s/0x14u) + 4u/0x14u) + 3u/
 * @mutant s/0x0Du) == 1u) sor1/0x0Du) == 2u) sor1/
 * @mutant s/(frame == 3u || frame == 0x0Cu) \&\&/frame == 3u \&\&/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_part_follow(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x016C6Eu, call, "sor1_part_follow", 0u)
