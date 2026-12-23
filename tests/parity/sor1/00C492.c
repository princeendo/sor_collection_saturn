/*
 * $00C492 sor1_title_81: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFE00E 01 --set8 FFE00F 23 --set8 FFE10E 01 --set8 FFE10F 23 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 09 --set8 FFD968 05 --set8 FFD969 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 09 --set8 FFD968 05 --set8 FFD969 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 09 --set8 FFD968 05 --set8 FFD969 02 --setreg A0 FFFFD900
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/(left != 0u) {/(left == 0u) {/
 * @mutant s/ left != 0u ? / left == 0u ? /
 * @mutant s/(left != 0u) r/(left == 0u) r/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/        palette(11u);/        palette(12u);/
 * @mutant s/)make(1u, 0x80/)make(2u, 0x80/
 * @mutant s/e(1u, 0x80u);/e(1u, 0x81u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/t, 11u, 3/t, 12u, 3/
 * @mutant s/)make(2u, 0x88/)make(3u, 0x88/
 * @mutant s/e(2u, 0x88u);/e(2u, 0x89u);/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/t, 3u); /t, 4u); /
 * @mutant s/        (void)make(1u, 0x79u);/        (void)make(1u, 0x7Au);/
 * @mutant s/     sor1_w8(make(0u, 0x8Eu) + 0x58u, /     sor1_w8(make(1u, 0x8Eu) + 0x58u, /
 * @mutant s/0x8Eu) + 0x58u, 1u);/0x8Eu) + 0x59u, 1u);/
 * @mutant s/x8Eu) + 0x58u, 1u);/x8Eu) + 0x58u, 2u);/
 * @mutant s/ft == 0u;/ft == 1u;/
 * @mutant s/p, 0u, &/p, 1u, \&/
 * @mutant s/1, 0x001Fu);/1, 0x20u);/
 * @mutant s/)make(1u, 0x7D/)make(2u, 0x7D/
 * @mutant s/u, 0x64u);/u, 0x65u);/
 * @mutant s/p, 0x044Du, 0/p, 0x44Eu, 0/
 * @mutant s/u, 0x044Du, 0/u, 0x44Eu, 0/
 * @mutant s/u, 0x044Du, 0x800000u);/u, 0x044Du, 0x800001u);/
 * @mutant s/00Eu, 0u);/00Eu, 1u);/
 * @mutant s/10Eu, 0u);/10Eu, 1u);/
 * @mutant s/!= 0u ? /!= 1u ? /
 * @mutant s/ft != 0u) retu/ft != 1u) retu/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/map + 1u,/map - 1u,/
 * @mutant s/^        sor1_w8(make(0u, 0x8Eu) + 0x58u, 1u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^    sor1_w8(object, type);$//
 * @mutant s/^        sor1_story_level(object, 0u, 1, 0x001Fu);$//
 * @mutant s/^    sor1_story_map(map, 0x044Du, 0x800000u);$//
 * @mutant s/^    sor1_story_map(map + 1u, 0x044Du, 0x800000u);$//
 * @mutant s/^    sor1_story_fade(object, sor1_story_palette(12u));$//
 * @mutant s/^    sor1_w16(0xFFE00Eu, 0u);$//
 * @mutant s/^        sor1_w8(object + 0x69u, left != 0u ? left : sor1_r8(object + 0x68u));$//
 * @mutant s/^    sor1_palette_level(line, level, skip);$//
 * @mutant s/        sor1_w16(object + 0x54u, 0x28u);/        sor1_w16(object + 0x56u, 0x28u);/
 * @mutant s/        if (!counted(object + 0x54u)) return;/        if (!counted(object + 0x56u)) return;/
 * @mutant s/!counted(object + 0x54u)) {/!counted(object + 0x56u)) {/
 * @mutant s/ect + 0x54u, 0x64/ect + 0x56u, 0x64/
 * @mutant s/ + 0x68u, e/ + 0x6Au, e/
 * @mutant s/16(0xFFE00Eu, 0/16(0xFFE010u, 0/
 * @mutant s/ + 0x69u);/ + 0x6Bu);/
 * @mutant s/ + 0x69u, l/ + 0x6Bu, l/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_81(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C492u, call, "sor1_title_81", 0u)
