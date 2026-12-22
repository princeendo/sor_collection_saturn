/*
 * $010DA6 sor1_score_add_entry: the end A6, the entry D7. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 19 --set8 FFFF13 50 --setreg A6 FFFFFF14 --setreg D7 9
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 09 --set8 FFFF12 99 --set8 FFFF13 99 --setreg A6 FFFFFF14 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 99 --set8 FFFF12 99 --set8 FFFF13 99 --setreg A6 FFFFFF14 --setreg D7 0
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 99 --set8 FFFF12 99 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 2
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 99 --set8 FFFF12 00 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 B
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 01 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 50 --set8 FFFF12 00 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 D
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 50 --set8 FFFF13 00 --setreg A6 FFFFFF14 --setreg D7 10
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 08 --set8 FFFF13 99 --setreg A6 FFFFFF14 --setreg D7 12
 * @sweep FFFF00 0 0 --set8 FFFF10 12 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 95 --setreg A6 FFFFFF14 --setreg D7 13
 * @mutant s/+ carry > 9u) sum += 6u/+ carry > 10u) sum += 6u/
 * @mutant s/+ carry > 9u) sum += 6u/> 9u) sum += 6u/
 * @mutant s/sum > 0x9Fu/sum > 0xA0u/
 * @mutant s/sum += 0x60u/sum += 0x50u/
 * @mutant s/carry != 0u \&\& (entry\[0\] \& 0x80u) == 0u/carry != 0u/
 * @mutant s/if (carry != 0u \&\& (entry/if ((entry/
 * @mutant s/0x00999900u/0x00999999u/
 * @mutant s/index \* 4u), 4u/index * 2u), 4u/
 * @mutant s/i <= 3u/i <= 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_score_add_entry(in->a[6], (uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x010DA6u, call, "sor1_score_add_entry", 0u)
