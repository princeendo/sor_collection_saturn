/*
 * $00BB18 sor1_story_8d: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --setreg A0 FFFFD900
 * @mutant s/x30u) == 0u) {/x30u) != 0u) {/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/u) == 0u) {/u) == 1u) {/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/x54u, 0x90u);/x54u, 0x91u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/dd(0xFFFFu, 0/dd(0x10000u, 0/
 * @mutant s/u, 0x00980080u);/u, 0x980081u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^        sor1_w16(object + 0x54u, 0x90u);$//
 * @mutant s/^        sor1_scroll_b_add(0xFFFFu, 0x00980080u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/ + 0x30u) =/ + 0x32u) =/
 * @mutant s/ect + 0x54u, 0x90/ect + 0x56u, 0x90/
 * @mutant s/(counted(object + 0x54u)) {/(counted(object + 0x56u)) {/
 * @mutant s/ + 0x66u)) / + 0x68u)) /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_8d(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BB18u, call, "sor1_story_8d", 0u)
