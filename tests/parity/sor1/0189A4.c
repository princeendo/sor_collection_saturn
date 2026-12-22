/*
 * $0189A4 sor1_score_add: the end of the score A4, of what is added A5. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 05 --set8 FFFC3F 00 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 01 --set8 FFFF0A 99 --set8 FFFF0B 99 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 01 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 45 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 55 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 04 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 06 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 00 --set8 FFFF0A 50 --set8 FFFF0B 00 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 50 --set8 FFFC3F 00 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 99 --set8 FFFF0A 99 --set8 FFFF0B 99 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 00 --set8 FFFC3F 01 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 99 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 01 --set8 FFFC3E 00 --set8 FFFC3F 00 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @sweep FFFF00 0 0 --set8 FFFF08 77 --set8 FFFF09 99 --set8 FFFF0A 90 --set8 FFFF0B 00 --set8 FFFF0C 33 --set8 FFFC3C 55 --set8 FFFC3D 00 --set8 FFFC3E 09 --set8 FFFC3F 99 --setreg A4 FFFF0C --setreg A5 FFFC40
 * @mutant s/carry > 9u) sum/carry > 10u) sum/
 * @mutant s/sum > 0x9Fu/sum > 0xA0u/
 * @mutant s/+ b + carry;/+ b;/
 * @mutant s/0x00999900u/0x00999999u/
 * @mutant s/end - 4u/end - 3u/
 * @mutant s/(b \& 0x0Fu) + carry/(b \& 0x0Fu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_score_add(in->a[4], in->a[5]);
    return true;
}

SOR1_PARITY_ENTRY(0x0189A4u, call, "sor1_score_add", 0u)
