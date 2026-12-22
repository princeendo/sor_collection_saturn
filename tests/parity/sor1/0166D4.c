/*
 * $0166D4 sor1_beaten_cry: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 58 --set8 FFFA05 00 --set8 FFD95D 00 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 00 --set8 FFBA33 00 --set8 FFFA79 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFFA05 40 --set8 FFD95D 00 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 00 --set8 FFBA33 05 --set8 FFFA79 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFFA05 40 --set8 FFD95D 01 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 00 --set8 FFBA33 01 --set8 FFFA79 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFFA05 40 --set8 FFD95D 01 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 00 --set8 FFBA33 00 --set8 FFFA79 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFFA05 40 --set8 FFD95D 01 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 FF --set8 FFBA33 FF --set8 FFFA79 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFD900 57 --set8 FFFA05 20 --set8 FFD95D 01 --set8 FFD95E BA --set8 FFD95F 00 --set8 FFBA32 00 --set8 FFBA33 00 --set8 FFFA79 00 --setreg A0 FFD900
 * @mutant s/== 0x58u ? 0xD5u/== 0x58u ? 0xD6u/
 * @mutant s/0x40u) != 0u \&\&/0x20u) != 0u \&\&/
 * @mutant s/0x5Du) == 0u ||/0x5Du) != 0u ||/
 * @mutant s/0x32u) <= 0/0x32u) < 0/
 * @mutant s/(int16_t)sor1_r16(sor1_r16/sor1_r16(sor1_r16/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_beaten_cry(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0166D4u, call, "sor1_beaten_cry", 0u)
