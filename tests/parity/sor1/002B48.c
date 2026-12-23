/*
 * $002B48 sor1_player_again: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFFF20 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFF20 01 --set8 FFFF23 00 --set8 FFB801 FE --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFF20 00 --set8 FFFF23 05 --set8 FFFF08 00 --set8 FFFF09 FF --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFFF0C 00 --set8 FFFF0D 00 --set8 FFFF0E 00 --set8 FFFF0F 00 --set8 FFFF10 00 --set8 FFFF11 00 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFF14 00 --set8 FFFF15 00 --set8 FFFF16 00 --set8 FFFF17 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 01 --set8 FFFFB9 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFFF20 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 01 --set8 FFFF10 00 --set8 FFFF11 FF --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 01 --set8 FFFFB9 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8D0 02 --set8 FFB8CB 08 --set8 FFFF23 01 --set8 FFFF20 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8D0 00 --set8 FFB8CB 08 --set8 FFFF20 01 --set8 FFFF23 00 --set8 FFFF08 00 --set8 FFFF09 00 --set8 FFFF0A 00 --set8 FFFF0B 00 --set8 FFFF10 00 --set8 FFFF11 FF --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFFB6 00 --set8 FFFFB7 00 --set8 FFFFB8 01 --set8 FFFFB9 00 --setreg A0 FFFFB880
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/0xFFFF20u : 0xFFFF23u/0xFFFF23u : 0xFFFF20u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/    sor1_object_clear(player);//
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/0x50u, who/0x50u, 0u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/1u : 15u/15u : 1u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/player + 1u, 1u/player + 1u, 0u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/0x59u, 4u/0x59u, 0u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/        sor1_player_enter(player);//
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/0xFFFF08u : 0xFFFF10u/0xFFFF10u : 0xFFFF08u/
 * @mutant /sor1_player_again(uint32_t player/,/^}/s/0x4Bu, 0x80u/0x4Bu, 0x40u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_again(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002B48u, call, "sor1_player_again", 0u)
