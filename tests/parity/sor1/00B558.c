/*
 * $00B558 sor1_title_build: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE00E 01 --set8 FFE00F 23 --set8 FFE10E 01 --set8 FFE10F 23
 * @mutant s/le < 0x/le <= 0x/
 * @mutant s/ 7u; i-- != 0u;) pal/ 7u; i-- == 0u;) pal/
 * @mutant s/ (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map, 0/ (uint32_t map = 2u; map-- == 0u;) sor1_story_map(map, 0/
 * @mutant s/ (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map + / (uint32_t map = 2u; map-- == 0u;) sor1_story_map(map + /
 * @mutant s/ 5u; i-- != 0u;) sor/ 5u; i-- == 0u;) sor/
 * @mutant s/x80u) == 0u; }/x80u) != 0u; }/
 * @mutant s/L, 0x9011u, 2/L, 0x9012u, 2/
 * @mutant s/011u, 2u);/011u, 3u);/
 * @mutant s/000u, 4u);/000u, 5u);/
 * @mutant s/-- != 0u;) pal/-- != 1u;) pal/
 * @mutant s/ta(0x00B5A0u + /ta(0xB5A1u + /
 * @mutant s/et(0x01880000u, 0/et(0x1880001u, 0/
 * @mutant s/    for (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map, /    for (uint32_t map = 3u; map-- != 0u;) sor1_story_map(map, /
 * @mutant s/32_t map = 2u; map-- != 0u;) sor1_story_map(map, 0/32_t map = 2u; map-- != 1u;) sor1_story_map(map, 0/
 * @mutant s/0D6u, 0x800000u);/0D6u, 0x800001u);/
 * @mutant s/    sor1_story_map(8u, 0xC39Au, 0x800000u);/    sor1_story_map(8u, 0xC39Bu, 0x800000u);/
 * @mutant s/    sor1_story_map(8u, 0xC39Au, 0x800000u);/    sor1_story_map(8u, 0xC39Au, 0x800001u);/
 * @mutant s/32_t map = 2u; map-- != 0u;) sor1_story_map(map + /32_t map = 2u; map-- != 1u;) sor1_story_map(map + /
 * @mutant s/ : 9u), / : 10u), /
 * @mutant s/), 0x044Du, 0/), 0x44Eu, 0/
 * @mutant s/    sor1_w8(make(0u, 0x8Eu) + 0x58u, oth/    sor1_w8(make(1u, 0x8Eu) + 0x58u, oth/
 * @mutant s/ + 0x58u, o/ + 0x59u, o/
 * @mutant s/ ? 1u : / ? 2u : /
 * @mutant s/(make(2u, 0x6E/(make(3u, 0x6E/
 * @mutant s/0x6Eu) + 0x58u, 1u);/0x6Eu) + 0x59u, 1u);/
 * @mutant s/(make(2u, 0x6F/(make(3u, 0x6F/
 * @mutant s/u, 0x6Fu) +/u, 0x70u) +/
 * @mutant s/x6Fu) + 0x58u, 1u);/x6Fu) + 0x58u, 2u);/
 * @mutant s/ta(0x00B6D8u + /ta(0xB6D9u + /
 * @mutant s/0\]) + 0x58u, 1u);/0]) + 0x59u, 1u);/
 * @mutant s/u, 0x80u) +/u, 0x81u) +/
 * @mutant s/x80u) + 0x58u, 1u);/x80u) + 0x58u, 2u);/
 * @mutant s/)make(1u, 0x88/)make(2u, 0x88/
 * @mutant s/(make(1u, 0x75/(make(2u, 0x75/
 * @mutant s/5u) + 0x58u, 1u);/5u) + 0x59u, 1u);/
 * @mutant s/x75u) + 0x58u, 1u);/x75u) + 0x58u, 2u);/
 * @mutant s/u, 0x76u) +/u, 0x77u) +/
 * @mutant s/x76u) + 0x58u, 1u);/x76u) + 0x58u, 2u);/
 * @mutant s/A0Eu, 2u);/A0Eu, 3u);/
 * @mutant s/N, 1u) &/N, 2u) \&/
 * @mutant s/== 0u; }/== 1u; }/
 * @mutant s/00Eu, 0u);/00Eu, 1u);/
 * @mutant s/A0u + i, /A0u - i, /
 * @mutant s/u, 0x8Eu) + 0x58u, ot/u, 0x8Eu) - 0x58u, ot/
 * @mutant s/Fu) + 0x5/Fu) - 0x5/
 * @mutant s/D8u + i, /D8u - i, /
 * @mutant s/0u) + 0x5/0u) - 0x5/
 * @mutant s/6u) + 0x5/6u) - 0x5/
 * @mutant s/^    sor1_planes_clear();$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, 0x46200000u, 4u);$//
 * @mutant s/^    sor1_scroll_set(0x01880000u, 0x00DF0000u);$//
 * @mutant s/^    sor1_w8(make(0u, 0x8Eu) + 0x58u, other_text ? 1u : 0u);$//
 * @mutant s/^    sor1_w8(make(2u, 0x6Fu) + 0x58u, 1u);$//
 * @mutant s/^        sor1_w8(make(1u, 0x75u) + 0x58u, 1u);$//
 * @mutant s/^        sor1_w8(make(1u, 0x76u) + 0x58u, 1u);$//
 * @mutant s/^    (void)sor1_object_find(group, 0u, &object);$//
 * @mutant s/^    sor1_w16(0xFFE00Eu, 0u);$//
 * @mutant s/^    sor1_w16(0xFFE10Eu, 0u);$//
 * @mutant s/ < 0xFF3080u;) / < 0xFF3082u;) /
 * @mutant s/16(0xFFE00Eu, 0/16(0xFFE010u, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_title_build();
    return true;
}

SOR1_PARITY_ENTRY(0x00B558u, call, "sor1_title_build", 0u)
