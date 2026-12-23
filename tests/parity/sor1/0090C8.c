/*
 * $0090C8 sor1_opening_mode_end: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFB858 00
 * @sweep FFFF00 0 0 --set8 FFB858 01
 * @mutant / sor1_opening_mode_end(/,/^}/s/0xFFB858u) != 0u/0xFFB858u) == 0u/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^        sor1_object_clear_12b02(0xFFB800u);/        ;/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^        screen_off();/        ;/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^        sor1_title_build();/        ;/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^        screen_on();/        ;/
 * @mutant / sor1_opening_mode_end(/,/^}/s/0x012Cu/0x012Du/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^        next_mode();/        ;/
 * @mutant / sor1_opening_mode_end(/,/^}/s/^    sor1_objects_frame_all();/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_opening_mode_end();
    return true;
}

SOR1_PARITY_ENTRY(0x0090C8u, call, "sor1_opening_mode_end", 0u)
