/*
 * $00BCA2 sor1_story_8a: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFB900 20 --set8 FFB980 84 --set8 FFB9B7 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD918 00 --set8 FFD919 78 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 04 --set8 FFD927 00 --set8 FFB900 20 --set8 FFB980 8B --set8 FFB9DA 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD918 00 --set8 FFD919 79 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 04 --set8 FFD927 00 --set8 FFB900 20 --set8 FFB980 8B --set8 FFB9DA 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD918 80 --set8 FFD919 00 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 04 --set8 FFD927 00 --set8 FFB900 20 --set8 FFB980 8B --set8 FFB9DA 00 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/u) <= 0x/u) < 0x/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/        flags_on(object, 0x0Au);/        flags_on(object, 0xBu);/
 * @mutant s/nd(0x84u) +/nd(0x85u) +/
 * @mutant s/ + 0x37u, 1/ + 0x38u, 1/
 * @mutant s/x37u, 1u);/x37u, 2u);/
 * @mutant s/u, 0x64u);/u, 0x65u);/
 * @mutant s/u, 0xBEu);/u, 0xBFu);/
 * @mutant s/(object, 0x03ED66u, 2u, 0x6/(object, 0x3ED67u, 2u, 0x6/
 * @mutant s/D66u, 2u, 0x61/D66u, 3u, 0x61/
 * @mutant s/, 2u, 0x61BDu);/, 2u, 0x61BEu);/
 * @mutant s/    } else if (state == 1u) {/    } else if (state == 2u) {/
 * @mutant s/<= 0x78u) {/<= 0x79u) {/
 * @mutant s/nd(0x8Bu) +/nd(0x8Cu) +/
 * @mutant s/x5Au, 1u);/x5Au, 2u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/nd(1u, t/nd(2u, t/
 * @mutant s/4u) + 0x3/4u) - 0x3/
 * @mutant s/Bu) + 0x5/Bu) - 0x5/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^        sor1_w16(object + 0x18u, 0x64u);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0xBEu);$//
 * @mutant s/^        sor1_w32(object + 0x24u, 0x400u);$//
 * @mutant s/^        sor1_state_next(object, 0x03ED66u, 2u, 0x61BDu);$//
 * @mutant s/^            sor1_move(object);$//
 * @mutant s/^        sor1_w8(find(0x8Bu) + 0x5Au, 1u);$//
 * @mutant s/^    (void)sor1_object_find(1u, type, &object);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ect + 0x18u, 0x64/ect + 0x1Au, 0x64/
 * @mutant s/ect + 0x10u, 0xBE/ect + 0x12u, 0xBE/
 * @mutant s/ + 0x24u, 0/ + 0x26u, 0/
 * @mutant s/ + 0x18u) </ + 0x1Au) </
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_8a(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BCA2u, call, "sor1_story_8a", 0u)
