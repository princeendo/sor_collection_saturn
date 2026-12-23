/*
 * $00D362 sor1_story_sprite_2: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000030 00 --set8 000001 00 --set8 000018 11 --set8 000019 11 --set8 000010 22 --set8 000011 22 --set8 00000A 44
 * @sweep FFFF00 0 0 --set8 000030 01 --set8 000001 00 --set8 000018 11 --set8 000019 11 --set8 000010 22 --set8 000011 22 --set8 00000A 44
 * @sweep FFFF00 0 0 --set8 000030 02 --set8 000001 00 --set8 000018 11 --set8 000019 11 --set8 000010 22 --set8 000011 22 --set8 00000A 44
 * @mutant s/state == 1u) r/state != 1u) r/
 * @mutant s/te == 2u/te != 2u/
 * @mutant s/te != 0u/te == 0u/
 * @mutant s/t, 0x415Du, 1/t, 0x415Eu, 1/
 * @mutant s/u, 1u); /u, 2u); /
 * @mutant s/== 1u) r/== 2u) r/
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/te != 0u) {/te != 1u) {/
 * @mutant s/t, 0x0Au);/t, 0xBu);/
 * @mutant s/u, 0x88u);/u, 0x89u);/
 * @mutant s/u, 0x48u);/u, 0x49u);/
 * @mutant s/t, 0x03A300u, t/t, 0x3A301u, t/
 * @mutant s/^    sor1_w16(object + 0x18u, 0x88u);$//
 * @mutant s/^    sor1_w16(object + 0x10u, 0x48u);$//
 * @mutant s/^    sor1_state_next_0(object, 0x03A300u, tile);$//
 * @mutant s/^    sor1_w8(object + 0x0Au, frame);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x18u, 0/ + 0x1Au, 0/
 * @mutant s/ + 0x10u, 0/ + 0x12u, 0/
 * @mutant s/ + 0x0Au, f/ + 0xCu, f/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_sprite_2(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D362u, call, "sor1_story_sprite_2", 0u)
