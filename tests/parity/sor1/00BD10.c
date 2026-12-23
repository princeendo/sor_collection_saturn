/*
 * $00BD10 sor1_story_8b: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFD959 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 07 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 07 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD959 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 03 --set8 FFD959 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 04 --set8 FFD959 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --set8 FFD959 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD95A 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD95A 01 --set8 FFD958 02 --set8 FFB900 87 --set8 FFB980 89 --set8 FFB958 00 --set8 FFB9D8 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD95A 01 --set8 FFD958 02 --set8 FFB900 89 --set8 FFB980 87 --set8 FFB958 00 --set8 FFB9D8 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD95A 01 --set8 FFD958 02 --setreg A0 FFFFD900
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/te <= 5u/te < 5u/
 * @mutant s/state == 6u) {/state != 6u) {/
 * @mutant s/x5Au) == 0u) r/x5Au) != 0u) r/
 * @mutant s/te <= 9u/te < 9u/
 * @mutant s/state == 7u) {/state != 7u) {/
 * @mutant s/state == 7u ? /state != 7u ? /
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/ i < 16/ i <= 16/
 * @mutant s/ex < 4u/ex <= 4u/
 * @mutant s/ {{0xC8u, t/ {{0xC9u, t/
 * @mutant s/, {0xC8u, t/, {0xC9u, t/
 * @mutant s/, {0x230u, t/, {0x231u, t/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/ - 1u\]\.t/ - 2u].t/
 * @mutant s/ - 1u\]\.c/ - 2u].c/
 * @mutant s/== 6u) {/== 7u) {/
 * @mutant s/nd(0x87u) +/nd(0x88u) +/
 * @mutant s/x87u) + 0x58u, 1u);/x87u) + 0x58u, 2u);/
 * @mutant s/nd(0x89u) +/nd(0x8Au) +/
 * @mutant s/x89u) + 0x58u, 1u);/x89u) + 0x58u, 2u);/
 * @mutant s/t, 7u);/t, 8u);/
 * @mutant s/== 7u) {/== 8u) {/
 * @mutant s/      sor1_w8(object + 0x58u, 0u);/      sor1_w8(object + 0x58u, 1u);/
 * @mutant s/ ? 8u : / ? 9u : /
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/ta(0x03F4FEu + /ta(0x3F4FFu + /
 * @mutant s/ < 16u; i/ < 17u; i/
 * @mutant s/ < 4u ? / < 5u ? /
 * @mutant s/ : 0u);/ : 1u);/
 * @mutant s/EA6u + index \* 4u, 4u);/EA6u + index * 5u, 4u);/
 * @mutant s/ + 0x4100u));/ + 0x4101u));/
 * @mutant s/      set_state(object, (uint8_t)(state + 1u));/      set_state(object, (uint8_t)(state - 1u));/
 * @mutant s/\[state - 1u\]\.pa/[state + 1u].pa/
 * @mutant s/7u) + 0x5/7u) - 0x5/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/(index + 1u));/(index - 1u));/
 * @mutant s/46u + i, /46u - i, /
 * @mutant s/(index + 1u) : /(index - 1u) : /
 * @mutant s/try + 2))/try - 2))/
 * @mutant s/ry) + 0x4/ry) - 0x4/
 * @mutant s/^        sor1_w16(object + 0x54u, steps\[state - 1u\]\.time);$//
 * @mutant s/^        sor1_w8(find(0x89u) + 0x58u, 1u);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 0x14u);$//
 * @mutant s/^            sor1_w8(object + 0x58u, 0u);$//
 * @mutant s/^    (void)sor1_object_find(1u, type, &object);$//
 * @mutant s/^    sor1_w8(object + 0x58u, index < 4u ? (uint8_t)(index + 1u) : 0u);$//
 * @mutant s/^    sor1_w16(object + 0x54u, sor1_be16(entry + 2));$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/        if (!counted(object + 0x54u)) return;/        if (!counted(object + 0x56u)) return;/
 * @mutant s/ect + 0x54u, step/ect + 0x56u, step/
 * @mutant s/ + 0x5Au) =/ + 0x5Cu) =/
 * @mutant s/       sor1_w8(object + 0x58u, 0u);/       sor1_w8(object + 0x5Au, 0u);/
 * @mutant s/ + 0x59u, (/ + 0x5Bu, (/
 * @mutant s/dex + 1u));/dex + 3u));/
 * @mutant s/x = sor1_r8(object + 0x58u);/x = sor1_r8(object + 0x5Au);/
 * @mutant s/ + 1u) :/ + 3u) :/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_8b(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BD10u, call, "sor1_story_8b", 0u)
