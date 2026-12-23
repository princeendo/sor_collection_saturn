/*
 * $010CA8 sor1_time_add: the entry D7. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB00 77 --set8 FFFB01 01 --set8 FFFB02 55 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA52 00 --set8 FFFA49 00 --set8 FFFA4A 00 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFB00 77 --set8 FFFB01 50 --set8 FFFB02 55 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA52 00 --set8 FFFA49 00 --set8 FFFA4A 00 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFB00 77 --set8 FFFB01 02 --set8 FFFB02 55 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA52 00 --set8 FFFA49 00 --set8 FFFA4A 00 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFB00 77 --set8 FFFB01 00 --set8 FFFB02 55 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA52 00 --set8 FFFA49 00 --set8 FFFA4A 00 --setreg D7 C
 * @sweep FFFF00 0 0 --set8 FFFB00 77 --set8 FFFB01 00 --set8 FFFB02 55 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFA52 00 --set8 FFFA49 00 --set8 FFFA4A 00 --setreg D7 0
 * @mutant s/0xFFFB02u, index/0xFFFB02u, 0u/
 * @mutant s/0xFFFB01u) == 0u/0xFFFB01u) <= 1u/
 * @mutant s/0xFFFA52u, 1u/0xFFFA52u, 2u/
 * @mutant s/0xFFFA49u, 3u/0xFFFA49u, 2u/
 * @mutant s/0xFFFA4Au, 0xFFu/0xFFFA4Au, 0xFEu/
 * @mutant s/0xE1u/0xE2u/
 * @mutant s/sor1_sound_queue(0xE1u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_time_add((uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x010CA8u, call, "sor1_time_add", 0u)
