/*
 * $00BB94 sor1_story_8c: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFF4FA 01 --set8 FFF4FB 23 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD968 03 --set8 FFD969 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD968 03 --set8 FFD969 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD968 03 --set8 FFD969 02 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/        flags_on(object, 0x0Au);/        flags_on(object, 0xBu);/
 * @mutant s/x18u, 0x90u);/x18u, 0x91u);/
 * @mutant s/x10u, 0xC8u);/x10u, 0xC9u);/
 * @mutant s/(object, 0x03ED66u, 2u, 0xE/(object, 0x3ED67u, 2u, 0xE/
 * @mutant s/D66u, 2u, 0xE1/D66u, 3u, 0xE1/
 * @mutant s/u, 0xE1BDu);/u, 0xE1BEu);/
 * @mutant s/x0Au, 1u);/x0Au, 2u);/
 * @mutant s/x68u, 3u);/x68u, 4u);/
 * @mutant s/x69u, 3u);/x69u, 4u);/
 * @mutant s/u, 0x00ACu);/u, 0xADu);/
 * @mutant s/    } else if (state == 1u) {/    } else if (state == 2u) {/
 * @mutant s/t, 3u, 1/t, 4u, 1/
 * @mutant s/1, 0xDFFFu);/1, 0xE000u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^        sor1_w16(object + 0x18u, 0x90u);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0xC8u);$//
 * @mutant s/^        sor1_state_next(object, 0x03ED66u, 2u, 0xE1BDu);$//
 * @mutant s/^        sor1_w8(object + 0x0Au, 1u);$//
 * @mutant s/^        sor1_w8(object + 0x68u, 3u);$//
 * @mutant s/^        sor1_w8(object + 0x69u, 3u);$//
 * @mutant s/^        sor1_w16(0xFFF4FAu, 0x00ACu);$//
 * @mutant s/^        sor1_story_level(object, 3u, 1, 0xDFFFu);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ect + 0x18u, 0x90/ect + 0x1Au, 0x90/
 * @mutant s/ect + 0x10u, 0xC8/ect + 0x12u, 0xC8/
 * @mutant s/ + 0x0Au, 1/ + 0xCu, 1/
 * @mutant s/ + 0x68u, 3/ + 0x6Au, 3/
 * @mutant s/ + 0x69u, 3/ + 0x6Bu, 3/
 * @mutant s/16(0xFFF4FAu, 0/16(0xFFF4FCu, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_8c(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BB94u, call, "sor1_story_8c", 0u)
