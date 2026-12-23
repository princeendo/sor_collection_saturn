/*
 * $009102 sor1_title_mode: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA10 00 --set8 FFFA11 01 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA10 00 --set8 FFFA11 02 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFA10 00 --set8 FFFA11 00 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA10 00 --set8 FFFA11 01 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA10 00 --set8 FFFA11 02 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 80 --set8 FFFA10 00 --set8 FFFA11 00 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA10 00 --set8 FFFA11 01 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA10 00 --set8 FFFA11 02 --set8 FFFA0E 55
 * @sweep FFFF00 0 0 --set8 FFFC05 7F --set8 FFFA10 00 --set8 FFFA11 00 --set8 FFFA0E 55
 * @mutant / sor1_title_mode(/,/^}/s/0xFFFA0Eu, 0u/0xFFFA0Eu, 1u/
 * @mutant / sor1_title_mode(/,/^}/s/0x0010u/0x0014u/
 * @mutant / sor1_title_mode(/,/^}/s/^        sor1_objects_clear();/        ;/
 * @mutant / sor1_title_mode(/,/^}/s/SCENE_TIME) - 1u/SCENE_TIME) - 2u/
 * @mutant / sor1_title_mode(/,/^}/s/left == 0u/left == 1u/
 * @mutant / sor1_title_mode(/,/^}/s/^        demo_start();/        ;/
 * @mutant / sor1_title_mode(/,/^}/s/^    sor1_objects_frame_all();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_title_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x009102u, call, "sor1_title_mode", 0u)
