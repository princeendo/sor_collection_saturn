/*
 * $00997E sor1_enemy_cry: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD948 00 --set8 FFD900 26 --set8 FFD911 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 00 --set8 FFD900 26 --set8 FFD911 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 00 --set8 FFD900 21 --set8 FFD911 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 00 --set8 FFD900 21 --set8 FFD911 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 10 --set8 FFD900 26 --set8 FFD911 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 10 --set8 FFD900 26 --set8 FFD911 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 10 --set8 FFD900 21 --set8 FFD911 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD948 10 --set8 FFD900 21 --set8 FFD911 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @mutant s/if ((flags \& 0x10u) != 0u) return;//
 * @mutant s/flags | 0x10u/flags/
 * @mutant s/== 0x26u/== 0x27u/
 * @mutant s/0x11u) \& 1u) != 0u/0x11u) \& 1u) == 0u/
 * @mutant s/? 0xD5u/? 0xD6u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_enemy_cry(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00997Eu, call, "sor1_enemy_cry", 0u)
