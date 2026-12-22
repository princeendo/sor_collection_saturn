/*
 * $019074 sor1_camera_move_x: the plane A1. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE00A FF --set8 FFE00B FF --set8 FFE00C 00 --set8 FFE00D 00 --set8 FFE01E 01 --set8 FFE01F 00 --set8 FFE020 00 --set8 FFE021 00 --set8 FFE01A 02 --set8 FFE01B 00 --set8 FFE01C 00 --set8 FFE01D 00 --set8 FFE002 01 --set8 FFE003 00 --set8 FFE004 00 --set8 FFE005 00 --setreg A1 FFE000
 * @sweep FFFF00 0 0 --set8 FFE00A 00 --set8 FFE00B 01 --set8 FFE00C 00 --set8 FFE00D 00 --set8 FFE01E 01 --set8 FFE01F 00 --set8 FFE020 00 --set8 FFE021 00 --set8 FFE01A 02 --set8 FFE01B 00 --set8 FFE01C 00 --set8 FFE01D 00 --set8 FFE002 01 --set8 FFE003 FF --set8 FFE004 80 --set8 FFE005 00 --setreg A1 FFE000
 * @sweep FFFF00 0 0 --set8 FFE00A 00 --set8 FFE00B 00 --set8 FFE00C 00 --set8 FFE00D 00 --set8 FFE01E 7F --set8 FFE01F 00 --set8 FFE020 00 --set8 FFE021 00 --set8 FFE01A 7F --set8 FFE01B 00 --set8 FFE01C 00 --set8 FFE01D 00 --set8 FFE002 71 --set8 FFE003 FF --set8 FFE004 80 --set8 FFE005 00 --setreg A1 FFE000
 * @mutant s/lowest >= x) x = lowest/lowest >= x) x = highest/
 * @mutant s/highest <= x) x = highest/highest <= x) x = lowest/
 * @mutant s/2u) \& 0x3FFFu/2u) \& 0x7FFFu/
 * @mutant s/before \& 0x3FFFFFFFu/before \& 0x3FFF0000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_camera_move_x(in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x019074u, call, "sor1_camera_move_x", 0u)
