/*
 * $00C618 sor1_title_tiles: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 F0 --set8 FFD958 00 --set8 FFD90A 07 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 02 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 05 --set8 FF2BFF 5A --set8 FF2C00 A5 --set8 FF2C01 C3 --set8 FF2C10 77 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD956 00 --set8 FFD957 01 --set8 FFD950 00 --set8 FFD951 FF --set8 FFD952 16 --set8 FFD953 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFFA0E 00 --setreg A0 FFFFD900
 * @mutant s/at < 0x/at <= 0x/
 * @mutant s/om <= 0x/om < 0x/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/dd(0xFF60u, 0/dd(0xFF61u, 0/
 * @mutant s/F60u, 0x00DF0000u);/F60u, 0xDF0001u);/
 * @mutant s/      sor1_story_map(8u, 0xC39Au, 0x800000u)/      sor1_story_map(9u, 0xC39Au, 0x800000u)/
 * @mutant s/     sor1_story_map(8u, 0xC39Au, 0x800000u);/     sor1_story_map(8u, 0xC39Au, 0x800001u);/
 * @mutant s/        set_state(object, 2u);/        set_state(object, 3u);/
 * @mutant s/at += 0x80u) sor1/at += 0x81u) sor1/
 * @mutant s/A0Eu, 1u);/A0Eu, 2u);/
 * @mutant s/x54u, 0xA0u);/x54u, 0xA1u);/
 * @mutant s/        set_state(object, 3u);/        set_state(object, 4u);/
 * @mutant s/A0Eu, 0u);/A0Eu, 1u);/
 * @mutant s/ - 0x1600u, s/ - 0x1601u, s/
 * @mutant s/+= 0x11u;/+= 0x12u;/
 * @mutant s/ - 1u);/ - 2u);/
 * @mutant s/ft == 0u;/ft == 1u;/
 * @mutant s/8(from - 0x1600/8(from + 0x1600/
 * @mutant s/, from - 0x1600/, from + 0x1600/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/^        sor1_story_map(8u, 0xC39Au, 0x800000u);$//
 * @mutant s/^        sor1_w8(0xFFFA0Eu, 1u);$//
 * @mutant s/^        sor1_w32(object + 0x50u, 0x00FF1600u);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 0xA0u);$//
 * @mutant s/^            sor1_w8(0xFFFA0Eu, 0u);$//
 * @mutant s/^            sor1_w8(from - 0x1600u, sor1_r8(from));$//
 * @mutant s/^        sor1_w32(object + 0x50u, from - 0x1600u);$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/    switch (sor1_r8(object + 0x30u)) {/    switch (sor1_r8(object + 0x32u)) {/
 * @mutant s/w8(0xFFFA0Eu, 1/w8(0xFFFA10u, 1/
 * @mutant s/ + 0x50u, 0/ + 0x52u, 0/
 * @mutant s/u, 0x00FF1600u);/u, 0xFF1602u);/
 * @mutant s/ect + 0x54u, 0xA0/ect + 0x56u, 0xA0/
 * @mutant s/        sor1_w16(object + 0x56u, 6u);/        sor1_w16(object + 0x58u, 6u);/
 * @mutant s/w8(0xFFFA0Eu, 0/w8(0xFFFA10u, 0/
 * @mutant s/ + 0x56u)) / + 0x58u)) /
 * @mutant s/ + 0x50u);/ + 0x52u);/
 * @mutant s/<= 0x00FF2C00u);/<= 0xFF2C02u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_title_tiles(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00C618u, call, "sor1_title_tiles", 0u)
