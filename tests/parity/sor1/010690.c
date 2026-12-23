/*
 * $010690 sor1_count_round: the counter A1, the first value D6, the last D7; the new value D0. No route runs it: captured at a call whose A1 is in work RAM.
 *
 * @capture-at $00CFA4
 * @sweep FFFF00 0 0 --set8 FFFA19 00 --setreg A1 FFFFFA19 --setreg D6 0 --setreg D7 5
 * @sweep FFFF00 0 0 --set8 FFFA19 04 --setreg A1 FFFFFA19 --setreg D6 0 --setreg D7 5
 * @sweep FFFF00 0 0 --set8 FFFA19 05 --setreg A1 FFFFFA19 --setreg D6 0 --setreg D7 5
 * @sweep FFFF00 0 0 --set8 FFFA19 07 --setreg A1 FFFFFA19 --setreg D6 2 --setreg D7 5
 * @sweep FFFF00 0 0 --set8 FFFA19 FF --setreg A1 FFFFFA19 --setreg D6 1 --setreg D7 5
 * @sweep FFFF00 0 0 --set8 FFFA19 7F --setreg A1 FFFFFA19 --setreg D6 3 --setreg D7 90
 * @mutant s/value > last/value >= last/
 * @mutant s/value = first/value = 0u/
 * @mutant s/(counter) + 1u/(counter) + 2u/
 * @mutant s/sor1_w8(counter, value)/sor1_w8(counter + 1u, value)/
 * @mutant s/return value;/return first;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_count_round(in->a[1], (uint8_t)in->d[6], (uint8_t)in->d[7]) == (ref->end.d[0] & 0xFFu);
}

SOR1_PARITY_ENTRY(0x010690u, call, "sor1_count_round", 0u)
