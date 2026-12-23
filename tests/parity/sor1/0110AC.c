/*
 * $0110AC sor1_stage_tiles: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB00 00 --set8 FFFB01 55 --setreg D0 0
 * @mutant /^void sor1_stage_tiles(/,/^}/s/stage + 12u/stage + 13u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x34210403u/0x34210402u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x3836u/0x3835u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x502u/0x503u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/tilemaps(2u)/tilemaps(3u)/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/stage != 0u/stage > 1u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x39u/0x38u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF80F8u/0xFF80FAu/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF60A8u/0xFF60AAu/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFFFA21u, 8u/0xFFFA21u, 7u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFFFA23u, 8u/0xFFFA23u, 7u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFFFA25u, 8u/0xFFFA25u, 7u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFFFA22u, 0u/0xFFFA22u, 1u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF8058u/0xFF805Au/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF6008u/0xFF600Au/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF80D8u/0xFF80DAu/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF6088u/0xFF608Au/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x9204u/0x9205u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x06F2F0u/0x01DC0Au/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x50800003u/0x50820003u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x27u/0x26u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFF6006u, 2u/0xFF6006u, 3u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/sor1_time_add(0x10u)/sor1_time_add(0u)/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x5F400003u/0x5F420003u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x33333333u/0x33333332u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xEEEEEEEEu/0xEEEEEEE1u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x57C00003u/0x57C20003u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0xFFFFFFFFu/0xFFFFFFF1u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x7E400003u/0x7E420003u/
 * @mutant /^void sor1_stage_tiles(/,/^}/s/0x11111111u/0x11111112u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_stage_tiles();
    return true;
}

SOR1_PARITY_ENTRY(0x0110ACu, call, "sor1_stage_tiles", 0u)
