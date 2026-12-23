/*
 * $0088F2 sor1_letter_start: no argument: the original sets A1 to $0089A8. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 00 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 03 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 04 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 07 --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 0C --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 0D --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 02 --set8 FFF912 00 --set8 FFF913 0E --set8 FFF91A 00 --set8 FFF91B 03 --set8 FFF462 04 --set8 FFF463 44 --set8 FFF91C 00 --set8 FFF91D 10
 * @mutant s/== 0u) add_word(LETTER, 1u)/== 1u) add_word(LETTER, 1u)/
 * @mutant s/letter >= 0xFEu/letter > 0xFEu \&\& false/
 * @mutant s/add_word(STEP, 4u)/add_word(STEP, 2u)/
 * @mutant s/0x67C0u/0x47C0u/
 * @mutant s/letter \* 2u/letter/
 * @mutant s/sor1_w16(FADED, 0u)/sor1_w16(FADED, 1u)/
 * @mutant s/sor1_be16(command + 2)/sor1_be16(command)/
 * @mutant s/^        sor1_w16(LETTER, 0u);/        ;/
 * @mutant s/^    add_word(STEP, 2u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_letter_start(0x0089A8u);
    return true;
}

SOR1_PARITY_ENTRY(0x0088F2u, call, "sor1_letter_start", 0u)
