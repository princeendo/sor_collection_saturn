/*
 * $00904E sor1_opening_mode: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 15 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 16 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 00
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 06
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA30 80 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 10 --set8 FFFF00 00 --set8 FFFF01 04
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA30 05 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB06 00 --set8 FFFB07 00 --set8 FFFF00 00 --set8 FFFF01 06 --set8 FFFA31 05 --set8 FFFA33 04
 * @mutant / sor1_opening_mode(/,/^}/s/0xE1u/0xE2u/
 * @mutant / sor1_opening_mode(/,/^}/s/>= 0x16/>= 0x15/
 * @mutant / sor1_opening_mode(/,/^}/s/>= 0x16/> 0x16/
 * @mutant / sor1_opening_mode(/,/^}/s/(int8_t)//
 * @mutant / sor1_opening_mode(/,/^}/s/MODE, 0x0010u/MODE, 0x0014u/
 * @mutant / sor1_opening_mode(/,/^}/s/^        sor1_objects_clear();/        ;/
 * @mutant / sor1_opening_mode(/,/^}/s/0x7Fu/0x7Eu/
 * @mutant / sor1_opening_mode(/,/^}/s/0x0008u/0x000Au/
 * @mutant / sor1_opening_mode(/,/^}/s/^    sor1_script_step();/    ;/
 * @mutant / sor1_opening_mode(/,/^}/s/mode == 0u/mode == 4u/
 * @mutant / sor1_opening_mode(/,/^}/s/mode != 6u/mode != 4u/
 * @mutant / sor1_opening_mode(/,/^}/s/^    sor1_objects_frame_all();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_opening_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x00904Eu, call, "sor1_opening_mode", 0u)
