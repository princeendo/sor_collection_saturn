/*
 * $010B2E sor1_sprites_before: the sprites A3, their longwords less one D7, what the links go up by D6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 04 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22 --set8 FFDA20 01 --set8 FFDA21 02 --set8 FFDA22 03 --set8 FFDA23 00 --set8 FFDA24 33 --set8 FFDA25 33 --set8 FFDA26 44 --set8 FFDA27 44 --setreg A3 10BB8 --setreg D7 F --setreg D6 8
 * @sweep FFFF00 0 0 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B FD --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22 --set8 FFDA20 01 --set8 FFDA21 02 --set8 FFDA22 03 --set8 FFDA23 00 --set8 FFDA24 33 --set8 FFDA25 33 --set8 FFDA26 44 --set8 FFDA27 44 --setreg A3 10C38 --setreg D7 13 --setreg D6 A
 * @sweep FFFF00 0 0 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 00 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22 --set8 FFDA20 01 --set8 FFDA21 02 --set8 FFDA22 03 --set8 FFDA23 00 --set8 FFDA24 33 --set8 FFDA25 33 --set8 FFDA26 44 --set8 FFDA27 44 --setreg A3 109F6 --setreg D7 9 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFDA10 00 --set8 FFDA11 D8 --set8 FFDA12 05 --set8 FFDA13 03 --set8 FFDA14 86 --set8 FFDA15 A2 --set8 FFDA16 00 --set8 FFDA17 E0 --set8 FFDA18 00 --set8 FFDA19 F8 --set8 FFDA1A 05 --set8 FFDA1B 04 --set8 FFDA1C 11 --set8 FFDA1D 11 --set8 FFDA1E 22 --set8 FFDA1F 22 --set8 FFDA20 01 --set8 FFDA21 02 --set8 FFDA22 03 --set8 FFDA23 00 --set8 FFDA24 33 --set8 FFDA25 33 --set8 FFDA26 44 --set8 FFDA27 44 --setreg A3 1079A --setreg D7 15 --setreg D6 B
 * @mutant s/i < count \* 8u; i += 4u/i < count * 4u; i += 4u/
 * @mutant s/(sprite + links)/(sprite + 1u)/
 * @mutant s/& 0xFFu) != 0u; from/\& 0xFFu) > 4u; from/
 * @mutant s/to + 4u, sor1_r32(from + 4u)/to + 4u, sor1_r32(from)/
 * @mutant s/i < 512u; i += 128u/i < 384u; i += 128u/
 * @mutant s/sor1_copy112(0xFF9A00u/sor1_copy112(0xFF9A04u/
 * @mutant s/0xFFDC80u, 0u/0xFFDC80u, 1u/
 * @mutant s/^    sor1_w32(to, sprite);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_sprites_before(in->a[3], ((in->d[7] & 0xFFFFu) + 1u) / 2u, (uint8_t)in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x010B2Eu, call, "sor1_sprites_before", 0u)
