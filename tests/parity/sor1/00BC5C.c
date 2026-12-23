/*
 * $00BC5C sor1_story_89: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 00 --set8 FFD910 00 --set8 FFD911 47 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E E8 --set8 FFD91F 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 00 --set8 FFD910 00 --set8 FFD911 46 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E E8 --set8 FFD91F 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 00 --set8 FFD910 80 --set8 FFD911 01 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E E8 --set8 FFD91F 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD958 01 --set8 FFD910 00 --set8 FFD911 47 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E E8 --set8 FFD91F 00 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/    } else if (state == 1u) {/    } else if (state != 1u) {/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/x58u) != 0u) {/x58u) == 0u) {/
 * @mutant s/u) > 0x/u) >= 0x/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/t, 0x9Eu, 0/t, 0x9Fu, 0/
 * @mutant s/u, 0x44u, 0/u, 0x45u, 0/
 * @mutant s/u, 0xFFFFF900u, 1/u, 0xFFFFF901u, 1/
 * @mutant s/900u, 1u);/900u, 2u);/
 * @mutant s/    } else if (state == 1u) {/    } else if (state == 2u) {/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/    flags_on(object, 0x0Au);/    flags_on(object, 0xBu);/
 * @mutant s/t, 0x03ED66u, 0/t, 0x3ED67u, 0/
 * @mutant s/u, 0u, 0/u, 1u, 0/
 * @mutant s/, 0u, 0x61BDu);/, 0u, 0x61BEu);/
 * @mutant s/!= 0u) {/!= 1u) {/
 * @mutant s/ > 0x46u) {/ > 0x47u) {/
 * @mutant s/u, 0xF0u);/u, 0xF1u);/
 * @mutant s/t)(0x40u + /t)(0x41u + /
 * @mutant s/ & 0x0Fu)))/ \& 0x10u)))/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^    sor1_w16(object + 0x18u, y);$//
 * @mutant s/^    sor1_w16(object + 0x10u, x);$//
 * @mutant s/^    sor1_w32(object + 0x1Cu, speed);$//
 * @mutant s/^    sor1_state_next(object, 0x03ED66u, 0u, 0x61BDu);$//
 * @mutant s/^    sor1_w8(object + 0x0Au, frame);$//
 * @mutant s/^        sor1_w16(object + 0x10u, 0xF0u);$//
 * @mutant s/^        sor1_w16(object + 0x18u, (uint16_t)(0x40u + (sor1_random() & 0x0Fu)));$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x66u)) / + 0x68u)) /
 * @mutant s/ + 0x18u, y/ + 0x1Au, y/
 * @mutant s/ + 0x10u, x/ + 0x12u, x/
 * @mutant s/ + 0x1Cu, s/ + 0x1Eu, s/
 * @mutant s/ + 0x0Au, f/ + 0xCu, f/
 * @mutant s/ + 0x58u) !/ + 0x5Au) !/
 * @mutant s/ + 0x10u) >/ + 0x12u) >/
 * @mutant s/ect + 0x10u, 0xF0/ect + 0x12u, 0xF0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_89(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BC5Cu, call, "sor1_story_89", 0u)
