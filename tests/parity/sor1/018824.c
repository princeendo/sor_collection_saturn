/*
 * $018824 sor1_bonus_send: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA50 00 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @sweep FFFF00 0 0 --set8 FFFA50 01 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @sweep FFFF00 0 0 --set8 FFFA50 02 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @sweep FFFF00 0 0 --set8 FFFA50 03 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @sweep FFFF00 0 0 --set8 FFFA50 04 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @sweep FFFF00 0 0 --set8 FFFA50 05 --set8 FFFC3D 12 --set8 FFFC3E 34 --set8 FFFC3F 56 --set8 FFFC40 00 --set8 FFFC41 23 --set8 FFFC42 45 --set8 FFFC43 67 --set8 FFFC44 00 --set8 FFFC45 34 --set8 FFFC46 56 --set8 FFFC47 78 --set8 FFFC48 00 --set8 FFFC49 45 --set8 FFFC4A 67 --set8 FFFC4B 89 --set8 FFFC4C 00 --set8 FFFC4D 56 --set8 FFFC4E 78 --set8 FFFC4F 90
 * @mutant s/0x462A0003u/0x462C0003u/
 * @mutant s/0x472A0003u/0x472C0003u/
 * @mutant s/0x482A0003u/0x482C0003u/
 * @mutant s/0x4AAA0003u/0x4AAC0003u/
 * @mutant s/0x4BAA0003u/0x4BAC0003u/
 * @mutant s/0xFFFC39u/0xFFFC3Au/
 * @mutant s/0x47DBu/0x27DBu/
 * @mutant s/0xFFFA50u, 0u/0xFFFA50u, 1u/
 * @mutant s/i < 3u; i++) sor1_digits_send/i < 2u; i++) sor1_digits_send/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_bonus_send();
    return true;
}

SOR1_PARITY_ENTRY(0x018824u, call, "sor1_bonus_send", 0u)
