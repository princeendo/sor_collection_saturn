/*
 * $009214 sor1_ending_mode: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E8 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 03 --set8 FFFB07 E9 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 FF --set8 FFFB07 FF --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 80
 * @sweep FFFF00 0 0 --set8 FFFA30 80 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFC05 7F
 * @sweep FFFF00 0 0 --set8 FFFA30 11 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFC05 00
 * @sweep FFFF00 0 0 --set8 FFFA30 12 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFC05 00
 * @mutant / sor1_ending_mode(/,/^}/s/>= 0x12/>= 0x11/
 * @mutant / sor1_ending_mode(/,/^}/s/>= 0x12/> 0x12/
 * @mutant / sor1_ending_mode(/,/^}/s/<= 0x3E8/< 0x3E8/
 * @mutant / sor1_ending_mode(/,/^}/s/<= 0x3E8/<= 0x3E9/
 * @mutant / sor1_ending_mode(/,/^}/s/ \&\& start_pressed()//
 * @mutant / sor1_ending_mode(/,/^}/s/(int8_t)//
 * @mutant / sor1_ending_mode(/,/^}/s/(int16_t)//
 * @mutant / sor1_ending_mode(/,/^}/s/^        sor1_objects_clear();/        ;/
 * @mutant / sor1_ending_mode(/,/^}/s/0x000Cu/0x0010u/
 * @mutant / sor1_ending_mode(/,/^}/s/^    sor1_script_step();/    ;/
 * @mutant / sor1_ending_mode(/,/^}/s/^    sor1_objects_frame_all();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x009214u, call, "sor1_ending_mode", 0u)
