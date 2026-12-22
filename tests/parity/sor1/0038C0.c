/*
 * $0038C0 sor1_jump_steer: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 0C --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB81C 00 --set8 FFB81D 03 --set8 FFB81E 40 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB81C 00 --set8 FFB81D 03 --set8 FFB81E 20 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB81C FF --set8 FFB81D FC --set8 FFB81E C0 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB81C FF --set8 FFB81D FC --set8 FFB81E E0 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB81C FF --set8 FFB81D FB --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB81C 00 --set8 FFB81D 03 --set8 FFB81E 28 --set8 FFB81F 00 --set8 FFB830 01 --set8 FFB809 00 --setreg A0 FFB800
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB809 02 --set8 FFB830 01 --setreg A0 FFB800
 * @mutant s/speed = 0x6000/speed = 0x5000/
 * @mutant s/speed = -0x6000/speed = -0x5000/
 * @mutant s/speed > 0x38000/speed > 0x39000/
 * @mutant s/speed < -0x38000/speed < -0x3C000/
 * @mutant s/\& 0xFDu/\& 0xFFu/
 * @mutant s/| 2u);$/| 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_jump_steer(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0038C0u, call, "sor1_jump_steer", 0u)
