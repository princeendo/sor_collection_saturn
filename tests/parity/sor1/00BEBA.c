/*
 * $00BEBA sor1_story_85: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 00 --set8 FFD951 00 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 00 --set8 FFD951 01 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 00 --set8 FFD951 02 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 06 --set8 FFD951 20 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD950 00 --set8 FFD951 00 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 0B --set8 FFD951 C3 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 0C --set8 FFD951 03 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD950 0C --set8 FFD951 02 --set8 FF0000 5A --set8 FF0001 A5 --set8 FF0002 C3 --set8 FF0620 A5 --set8 FF0621 5A --set8 FF0622 3C --setreg A0 FFFFD900
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/    if (state == 0u) {/    if (state != 0u) {/
 * @mutant s/state == 1u &&/state != 1u \&\&/
 * @mutant s/1u && co/1u || co/
 * @mutant s/& 1u) != 0u ? /\& 1u) == 0u ? /
 * @mutant s/at < 0x/at <= 0x/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/    if (state == 0u) {/    if (state == 1u) {/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/        sor1_w16(object + 0x54u, 4u);/        sor1_w16(object + 0x54u, 5u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/== 1u &&/== 2u \&\&/
 * @mutant s/ & 1u) !/ \& 2u) !/
 * @mutant s/!= 0u ? /!= 1u ? /
 * @mutant s/ ? 0x0Fu : / ? 0x10u : /
 * @mutant s/ : 0xF0u;/ : 0xF1u;/
 * @mutant s/ < 0xC40);/ < 0xC41);/
 * @mutant s/ - 0xC40u));/ - 0xC41u));/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/00u + (ui/00u - (ui/
 * @mutant s/rom + 0x6/rom - 0x6/
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/^        sor1_w32(object + 0x50u, 0x00FF0620u);$//
 * @mutant s/^        sor1_w8(to, hide ? sor1_r8(to) & (uint8_t)~mask : sor1_r8(to) | (sor1_r8(from) & mask));$//
 * @mutant s/^    sor1_w16(object + 0x50u, (uint16_t)(at - 0xC40u));$//
 * @mutant s/ + 0x66u)) / + 0x68u)) /
 * @mutant s/    const uint8_t state = sor1_r8(object + 0x30u);/    const uint8_t state = sor1_r8(object + 0x32u);/
 * @mutant s/ + 0x50u, 0/ + 0x52u, 0/
 * @mutant s/u, 0x00FF0620u);/u, 0xFF0622u);/
 * @mutant s/        sor1_w16(object + 0x54u, 4u);/        sor1_w16(object + 0x56u, 4u);/
 * @mutant s/ counted(object + 0x54u)) {/ counted(object + 0x56u)) {/
 * @mutant s/ + 0x50u);/ + 0x52u);/
 * @mutant s/ + 0x620u;/ + 0x622u;/
 * @mutant s/ + 0x3Du);/ + 0x3Fu);/
 * @mutant s/ + 0x50u, (/ + 0x52u, (/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_85(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BEBAu, call, "sor1_story_85", 0u)
