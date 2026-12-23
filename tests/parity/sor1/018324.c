/*
 * $018324 sor1_score_add_times: the end A4, the entry D0, the times D6. No result. A D6 of 0 is 65536 times, more than a plain replay may run: @through-waits only raises that limit.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 1 --setreg D6 0 --setreg A4 FFFFFC4C
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 1 --setreg D6 1 --setreg A4 FFFFFC4C
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 1 --setreg D6 2 --setreg A4 FFFFFC4C
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 A --setreg D6 5 --setreg A4 FFFFFC4C
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 E --setreg D6 3 --setreg A4 FFFFFC50
 * @sweep FFFF00 0 0 --set8 FFFC48 00 --set8 FFFC49 00 --set8 FFFC4A 12 --set8 FFFC4B 34 --set8 FFFC4C 00 --set8 FFFC4D 00 --set8 FFFC4E 09 --set8 FFFC4F 00 --setreg D0 7 --setreg D6 63 --setreg A4 FFFFFC4C
 * @mutant s/--times != 0u/times-- != 0u/
 * @mutant s/--times != 0u/--times > 1u/
 * @mutant s/(end, index);/(end, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_score_add_times(in->a[4], (uint16_t)in->d[0], (uint16_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x018324u, call, "sor1_score_add_times", 0u)
