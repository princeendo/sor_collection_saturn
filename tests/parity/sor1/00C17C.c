/*
 * $00C17C sor1_story_83: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFD958 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD954 00 --set8 FFD955 03 --set8 FFD958 04 --set8 FFF400 0E --set8 FFF401 EE --set8 FFFA01 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD954 00 --set8 FFD955 02 --set8 FFF400 0E --set8 FFF401 EE --set8 FFFA01 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 03 --set8 FFF400 0E --set8 FFF401 EE --set8 FFFA01 00 --setreg A0 FFFFD900
 * @mutant s/te > 6u/te >= 6u/
 * @mutant s/te != 0u/te == 0u/
 * @mutant s/0u && !c/0u || !c/
 * @mutant s/state == 6u &&/state != 6u \&\&/
 * @mutant s/6u && so/6u || so/
 * @mutant s/u) == 2u/u) != 2u/
 * @mutant s/ i < 4u/ i <= 4u/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/!= 0u &&/!= 1u \&\&/
 * @mutant s/== 6u &&/== 7u \&\&/
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/400u, 0u);/400u, 1u);/
 * @mutant s/           sor1_w8(0xFFFA01u, 1u);/           sor1_w8(0xFFFA01u, 2u);/
 * @mutant s/), 0u, 1/), 1u, 1/
 * @mutant s/, 0u, 1u);/, 0u, 2u);/
 * @mutant s/        sor1_w16(object + 0x54u, 0x198u);/        sor1_w16(object + 0x54u, 0x199u);/
 * @mutant s/        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);/        sor1_w8(sor1_make_82(2u) + 0x58u, 1u);/
 * @mutant s/        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);/        sor1_w8(sor1_make_82(1u) + 0x58u, 2u);/
 * @mutant s/u, 0x2E8u);/u, 0x2E9u);/
 * @mutant s/), 1u, 1/), 2u, 1/
 * @mutant s/, 1u, 1u);/, 1u, 2u);/
 * @mutant s/), 2u, 2/), 3u, 2/
 * @mutant s/, 2u, 2u);/, 2u, 3u);/
 * @mutant s/or1_make_82(1u) + 0x58u, 2/or1_make_82(2u) + 0x58u, 2/
 * @mutant s/1u) + 0x58u, 2u);/1u) + 0x59u, 2u);/
 * @mutant s/u) + 0x58u, 2u);/u) + 0x58u, 3u);/
 * @mutant s/), 3u, 1/), 4u, 1/
 * @mutant s/, 3u, 1u);/, 3u, 2u);/
 * @mutant s/u, 0x30Cu);/u, 0x30Du);/
 * @mutant s/), 4u, 1/), 5u, 1/
 * @mutant s/ke_82(0u), 5u,/ke_82(1u), 5u,/
 * @mutant s/), 5u, 2/), 6u, 2/
 * @mutant s/, 5u, 2u);/, 5u, 3u);/
 * @mutant s/ke_82(0u), 6u,/ke_82(1u), 6u,/
 * @mutant s/, 6u, 3u);/, 6u, 4u);/
 * @mutant s/ke_82(0u), 22u/ke_82(1u), 22u/
 * @mutant s/), 22u, 0/), 23u, 0/
 * @mutant s/ 22u, 0u);/ 22u, 1u);/
 * @mutant s/ < 4u; i/ < 5u; i/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/        sor1_w8(sor1_make_82(1u) + 0x58u, 1u);/        sor1_w8(sor1_make_82(1u) - 0x58u, 1u);/
 * @mutant s/ke_82(1u) + 0x58u, 2u/ke_82(1u) - 0x58u, 2u/
 * @mutant s/    set_state(object, (uint8_t)(state + 1u));/    set_state(object, (uint8_t)(state - 1u));/
 * @mutant s/^            sor1_fill32(0xFFF400u, 0u);$//
 * @mutant s/^            sor1_w8(0xFFFA01u, 1u);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 0x2E8u);$//
 * @mutant s/^        sor1_w8(sor1_make_82(1u) + 0x58u, 2u);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 0x30Cu);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^    sor1_w32(made + 0x5Eu, sor1_story_palette(index));$//
 * @mutant s/^    sor1_w8(made + 0x58u, line);$//
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x54u) =/ + 0x56u) =/
 * @mutant s/32(0xFFF400u, 0/32(0xFFF402u, 0/
 * @mutant s/          sor1_w8(0xFFFA01u, 1u);/          sor1_w8(0xFFFA03u, 1u);/
 * @mutant s/        sor1_w16(object + 0x54u, 0x198u);/        sor1_w16(object + 0x56u, 0x198u);/
 * @mutant s/ect + 0x54u, 0x37/ect + 0x56u, 0x37/
 * @mutant s/ect + 0x54u, 0x30/ect + 0x56u, 0x30/
 * @mutant s/    set_state(object, (uint8_t)(state + 1u));/    set_state(object, (uint8_t)(state + 3u));/
 * @mutant s/ + 0x5Eu, s/ + 0x60u, s/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_83(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C17Cu, call, "sor1_story_83", 0u)
