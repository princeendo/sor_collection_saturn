/*
 * $012730 sor1_score_best: the player A0, the score A1; Z clear when it goes among the best.
 *
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 0F --set8 FFFFB9 FF --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 01 --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 C0 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 01 --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 C0 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 01 --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 C0 --set8 FFFFB7 00 --set8 FFFFB8 0F --set8 FFFFB9 FF --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 00 --set8 FFFFC0 0F --set8 FFFFC1 FF --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 00 --set8 FFFFC0 10 --set8 FFFFC1 01 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 00 --set8 FFFFC0 10 --set8 FFFFC1 00 --set8 FFFFBA 10 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 00 --set8 FFFFC0 10 --set8 FFFFC1 00 --set8 FFFFBA 0F --set8 FFFFBB FF --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 10 --set8 FFFFB9 00 --set8 FFFFC0 10 --set8 FFFFC1 00 --set8 FFFFBA 10 --set8 FFFFBB 01 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A F0 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 F0 --set8 FFFFB9 00 --set8 FFFFC0 00 --set8 FFFFC1 01 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB800 --setreg A1 FFFFFF08
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 10 --set8 FFFF0B 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 0F --set8 FFFFB9 FF --set8 FFFFC0 00 --set8 FFFFC1 00 --set8 FFFFBA 00 --set8 FFFFBB 00 --set8 FFFF4A FF --set8 FFFF56 FF --setreg A0 FFFFB880 --setreg A1 FFFFFF08
 * @mutant s/score) \& 0x3FFFFFFFu/score)/
 * @mutant s/0xFFFFB6u) \& 0x3FFFFFFFu/0xFFFFB6u)/
 * @mutant s/^    sor1_marks_clear(player);$//
 * @mutant s/return mine > last/return mine < last/
 * @mutant s/return low > second/return low < second/
 * @mutant s/low > sor1_r16(0xFFFFBAu)/low >= sor1_r16(0xFFFFBAu)/
 * @mutant s/0xFFFFC0u/0xFFFFBEu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_score_best(in->a[0], in->a[1]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x012730u, call, "sor1_score_best", 0u)
