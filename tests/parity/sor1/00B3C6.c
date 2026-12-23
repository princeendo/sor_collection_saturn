/*
 * $00B3C6 sor1_ending_load: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FF0000 11 --set8 FF061F 22 --set8 FF0620 33 --set8 FF0C1F 44 --set8 FF0C20 55 --set8 FF5DFF 66 --set8 FF5E00 77 --set8 FF61FF 88 --set8 FF6200 99 --set8 FFD9FF AA --set8 FFDA00 BB --set8 FFE3FF CC --set8 FFE400 DD --set8 FFE4FF EE --set8 FFE500 FF --set8 FFF402 01 --set8 FFF403 23 --set8 FFF418 01 --set8 FFF419 23 --setreg A0 FFFFD900
 * @dead $FFF600 $FFF7FF
 * @mutant s/ from < end;)/ from <= end;)/
 * @mutant s/ from < end; / from <= end; /
 * @mutant s/ck(0x2E2D2C2Bu);/ck(0x2E2D2C2Cu);/
 * @mutant s/ck(0x302Fu);/ck(0x3030u);/
 * @mutant s/ck(0u);/ck(1u);/
 * @mutant s/ck(13u);/ck(14u);/
 * @mutant s/u, 0x600u);/u, 0x601u);/
 * @mutant s/gs(1u);/gs(2u);/
 * @mutant s/u, 3u);/u, 4u);/
 * @mutant s/+= 0x80u) s/+= 0x81u) s/
 * @mutant s/rom + siz/rom - siz/
 * @mutant s/^    sor1_tiles_unpack(0x2E2D2C2Bu);$//
 * @mutant s/^    sor1_tiles_unpack(0x302Fu);$//
 * @mutant s/^    sor1_story_unpack(0u);$//
 * @mutant s/^    sor1_story_unpack(13u);$//
 * @mutant s/^    sor1_text_settings(1u);$//
 * @mutant s/^    sor1_w8(0xFFFA0Eu, 3u);$//
 * @mutant s/ar(0xFF0620u, 0/ar(0xFF0622u, 0/
 * @mutant s/u, 0xFF0C20u);/u, 0xFF0C22u);/
 * @mutant s/w8(0xFFFA0Eu, 3/w8(0xFFFA10u, 3/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_load();
    return true;
}

SOR1_PARITY_ENTRY(0x00B3C6u, call, "sor1_ending_load", 0u)
