/*
 * $00D08E sor1_story_b_left: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 03 --set8 000001 F0 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FF617C 00 --set8 FF617D 11 --set8 FF617E 00 --set8 FF617F 22 --set8 FF6180 00 --set8 FF6181 33 --set8 FF6182 00 --set8 FF6183 44
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 01
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 02 --set8 000030 01
 * @sweep FFFF00 0 0 --set8 000066 01 --set8 000067 01 --set8 000030 01
 * @sweep FFFF00 0 0 --set8 000066 00 --set8 000067 00 --set8 000030 01
 * @mutant s/x66u) != 0u) r/x66u) == 0u) r/
 * @mutant s/    flags_set(object, 1u);/    flags_set(object, 2u);/
 * @mutant s/dd(0xFFF8u, 0/dd(0xFFF9u, 0/
 * @mutant s/FF8u, 0x00DF0000u);/FF8u, 0xDF0001u);/
 * @mutant s/!= 0u) r/!= 1u) r/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/ect + 1u,/ect - 1u,/
 * @mutant s/ect + 1u)/ect - 1u)/
 * @mutant s/^    sor1_scroll_b_add(0xFFF8u, 0x00DF0000u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/ + 0x66u) !/ + 0x68u) !/
 * @mutant s/ + 1u, s/ + 3u, s/
 * @mutant s/ + 1u) |/ + 3u) |/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_b_left(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D08Eu, call, "sor1_story_b_left", 0u)
