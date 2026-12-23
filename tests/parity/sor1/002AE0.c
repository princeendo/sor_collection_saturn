/*
 * $002AE0 sor1_state_life: the player A0. No result. No route runs it: replayed at the calls of $001F7C, which the same table gives.
 *
 * @capture-at 001F7C
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB80D 01 --set8 FFFF20 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB80D 01 --set8 FFFF20 01 --set8 FFFF23 00 --set8 FFB801 FE --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB80D 01 --set8 FFFF20 00 --set8 FFFF23 05 --set8 FFFF08 00 --set8 FFFF09 FF --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFFF0C 00 --set8 FFFF0D 00 --set8 FFFF0E 00 --set8 FFFF0F 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFF14 00 --set8 FFFF15 00 --set8 FFFF16 00 --set8 FFFF17 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 01 --set8 FFFFB9 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB80D 01 --set8 FFFF20 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 01 --set8 FFFF10 00 --set8 FFFF11 FF --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 01 --set8 FFFFB9 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80D 02 --set8 FFFF20 01 --setreg A0 FFFFB800
 * @mutant /sor1_state_life(uint32_t player/,/^}/s/0x0Du/0x0Cu/
 * @mutant /sor1_state_life(uint32_t player/,/^}/s/    sor1_life_take(player);//
 * @mutant /sor1_state_life(uint32_t player/,/^}/s/    sor1_player_again(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_life(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002AE0u, call, "sor1_state_life", 0u)
