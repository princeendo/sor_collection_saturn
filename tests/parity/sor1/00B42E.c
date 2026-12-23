/*
 * $00B42E sor1_opening_load: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FF0000 11 --set8 FF061F 22 --set8 FF0620 33 --set8 FF0C1F 44 --set8 FF0C20 55 --set8 FF5DFF 66 --set8 FF5E00 77 --set8 FF61FF 88 --set8 FF6200 99 --set8 FFD9FF AA --set8 FFDA00 BB --set8 FFE3FF CC --set8 FFE400 DD --set8 FFE4FF EE --set8 FFE500 FF --set8 FFF402 01 --set8 FFF403 23 --set8 FFF418 01 --set8 FFF419 23 --setreg A0 FFFFD900
 * @dead $FFF600 $FFF7FF
 * @mutant s/; i-- != 0u;) /; i-- == 0u;) /
 * @mutant s/u) == 0u/u) != 0u/
 * @mutant s/map-- != 0u;) /map-- == 0u;) /
 * @mutant s/ from < end;)/ from <= end;)/
 * @mutant s/ from < end; / from <= end; /
 * @mutant s/u, 0x0EEEu);/u, 0xEEFu);/
 * @mutant s/u, 0x0888u);/u, 0x889u);/
 * @mutant s/; i-- != 0u;) sor1_s/; i-- != 1u;) sor1_s/
 * @mutant s/L, 0x40000000u, 4/L, 0x40000001u, 4/
 * @mutant s/000000u, 4u);/000000u, 5u);/
 * @mutant s/u, 0xC00u);/u, 0xC01u);/
 * @mutant s/L, 0x5AC00000u, 4/L, 0x5AC00001u, 4/
 * @mutant s/C00000u, 4u);/C00000u, 5u);/
 * @mutant s/u, 0x5900u);/u, 0x5901u);/
 * @mutant s/N, 1u) &/N, 2u) \&/
 * @mutant s/ & 0x80u) =/ \& 0x81u) =/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/ ? 8u : / ? 9u : /
 * @mutant s/ : 6u);/ : 7u);/
 * @mutant s/ ? 9u : / ? 10u : /
 * @mutant s/ : 7u);/ : 8u);/
 * @mutant s/L, 0x49A00002u, 4/L, 0x49A00003u, 4/
 * @mutant s/002u, 4u);/002u, 5u);/
 * @mutant s/u, 0x1A80u);/u, 0x1A81u);/
 * @mutant s/ck(10u);/ck(11u);/
 * @mutant s/ck(11u);/ck(12u);/
 * @mutant s/ck(12u);/ck(13u);/
 * @mutant s/ = 2u; m/ = 3u; m/
 * @mutant s/map-- != 0u;) sor1_s/map-- != 1u;) sor1_s/
 * @mutant s/p, 0x20D6u, 0/p, 0x20D7u, 0/
 * @mutant s/u, 0x800000u);/u, 0x800001u);/
 * @mutant s/gs(0u);/gs(1u);/
 * @mutant s/ck(0x25u);/ck(0x26u);/
 * @mutant s/+= 0x80u) s/+= 0x81u) s/
 * @mutant s/rom + siz/rom - siz/
 * @mutant s/^    sor1_w16(0xFFF402u, 0x0EEEu);$//
 * @mutant s/^    sor1_w16(0xFFF418u, 0x0888u);$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, 0x40000000u, 4u);$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, 0x5AC00000u, 4u);$//
 * @mutant s/^    sor1_story_unpack(japanese ? 8u : 6u);$//
 * @mutant s/^    sor1_story_unpack(japanese ? 9u : 7u);$//
 * @mutant s/^    sor1_dev_write(VDP_CTRL, 0x49A00002u, 4u);$//
 * @mutant s/^    sor1_story_unpack(10u);$//
 * @mutant s/^    sor1_story_unpack(11u);$//
 * @mutant s/^    sor1_story_unpack(12u);$//
 * @mutant s/^    sor1_text_settings(0u);$//
 * @mutant s/^    sor1_tiles_unpack(0x25u);$//
 * @mutant s/16(0xFFF402u, 0/16(0xFFF404u, 0/
 * @mutant s/16(0xFFF418u, 0/16(0xFFF41Au, 0/
 * @mutant s/nd(0xFF0BE0u, 0/nd(0xFF0BE2u, 0/
 * @mutant s/ar(0xFF5E00u, 0/ar(0xFF5E02u, 0/
 * @mutant s/u, 0xFF6200u);/u, 0xFF6202u);/
 * @mutant s/ar(0xFFE400u, 0/ar(0xFFE402u, 0/
 * @mutant s/u, 0xFFE500u);/u, 0xFFE502u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_opening_load();
    return true;
}

SOR1_PARITY_ENTRY(0x00B42Eu, call, "sor1_opening_load", 0u)
