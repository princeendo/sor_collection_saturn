/*
 * $00CFB8 sor1_players_apart: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFD952 B9 --set8 FFD953 80 --set8 FFD956 BA --set8 FFD957 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFB900 20 --set8 FFB980 68 --set8 FFBA00 66 --set8 FFBA80 67 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFD952 B9 --set8 FFD953 80 --set8 FFD956 BA --set8 FFD957 00 --set8 FFF400 0E --set8 FFF401 EE --set8 FFF480 0E --set8 FFF481 EE --set8 FFFA01 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFD952 B9 --set8 FFD953 80 --set8 FFD956 BA --set8 FFD957 00 --set8 FFF400 0E --set8 FFF401 EE --set8 FFF480 0E --set8 FFF481 EE --set8 FFFA01 00 --setreg A0 FFFFD900
 * @mutant s/te == 0u/te != 0u/
 * @mutant s/te != 1u/te == 1u/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/te == 0u) {/te == 1u) {/
 * @mutant s/ue(0xB5u);/ue(0xB6u);/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/        sor1_w16(object + 0x54u, 0x28u);/        sor1_w16(object + 0x54u, 0x29u);/
 * @mutant s/nd(0x66u));/nd(0x67u));/
 * @mutant s/nd(0x67u));/nd(0x68u));/
 * @mutant s/nd(0x68u));/nd(0x69u));/
 * @mutant s/!= 1u) r/!= 2u) r/
 * @mutant s/x10u, 8u);/x10u, 9u);/
 * @mutant s/oo + 0x10u, 0xFFF8u);/oo + 0x10u, 0xFFF9u);/
 * @mutant s/dd(0xFFF8u, 0/dd(0xFFF9u, 0/
 * @mutant s/u, 0x00480000u);/u, 0x480001u);/
 * @mutant s/u, 0x00DF0048u);/u, 0xDF0049u);/
 * @mutant s/dd(0xFFF8u, A/dd(0xFFF9u, A/
 * @mutant s/left, 2u);/left, 3u);/
 * @mutant s/ight, 2u);/ight, 3u);/
 * @mutant s/    sor1_w8(0xFFFA01u, 1u);/    sor1_w8(0xFFFA01u, 2u);/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/nd(1u, t/nd(2u, t/
 * @mutant s/eft = 0xFF0000u + sor1_r16(object/eft = 0xFF0000u - sor1_r16(object/
 * @mutant s/too = 0xFF0000u + sor1_r16(object/too = 0xFF0000u - sor1_r16(object/
 * @mutant s/eft + 0x1/eft - 0x1/
 * @mutant s/ght + 0x1/ght - 0x1/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/at) + add/at) - add/
 * @mutant s/^        sor1_sound_queue(0xB5u);$//
 * @mutant s/^        sor1_w16(object + 0x50u, (uint16_t)find(0x66u));$//
 * @mutant s/^        sor1_w16(object + 0x56u, (uint16_t)find(0x68u));$//
 * @mutant s/^        sor1_scroll_b_add(0xFFF8u, 0x00480000u);$//
 * @mutant s/^        sor1_scroll_b_add(8u, 0x00DF0048u);$//
 * @mutant s/^        sor1_scroll_a_add(0xFFF8u, ALL_LINES);$//
 * @mutant s/^    sor1_object_clear(0xFFF480u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^    (void)sor1_object_find(1u, type, &object);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/1_w16(object + 0x50u, (uint16_t)fin/1_w16(object + 0x52u, (uint16_t)fin/
 * @mutant s/ + 0x52u, (/ + 0x54u, (/
 * @mutant s/ + 0x56u, (/ + 0x58u, (/
 * @mutant s/ght = 0xFF0000u + sor1_r16(object + 0x50u);/ght = 0xFF0000u + sor1_r16(object + 0x52u);/
 * @mutant s/ + 0x56u);/ + 0x58u);/
 * @mutant s/!counted(object + 0x54u)) {/!counted(object + 0x56u)) {/
 * @mutant s/eft + 0x10u, 0xFF/eft + 0x12u, 0xFF/
 * @mutant s/ + 0x10u, 8/ + 0x12u, 8/
 * @mutant s/    sor1_w8(0xFFFA01u, 1u);/    sor1_w8(0xFFFA03u, 1u);/
 * @mutant s/ar(0xFFF400u); /ar(0xFFF402u); /
 * @mutant s/ar(0xFFF480u);/ar(0xFFF482u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_players_apart(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00CFB8u, call, "sor1_players_apart", 0u)
