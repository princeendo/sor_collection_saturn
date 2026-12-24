/*
 * $00358C sor1_player_fallen: the player A0; Z clear when it fell, but in stage 8.
 *
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 C0 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF20 02 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 BF --set8 FFB832 00 --set8 FFB833 50 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF20 02 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 80 --set8 FFB819 00 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF20 01 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 C0 --set8 FFB832 00 --set8 FFB833 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFF20 02 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 C0 --set8 FFB832 00 --set8 FFB833 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFFF20 00 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 C0 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFF20 02 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB818 01 --set8 FFB819 C0 --set8 FFB832 00 --set8 FFB833 50 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF20 01 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFFA71 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFC40 00 --setreg A0 FFFFB800
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/< 0x1C0u/<= 0x1C0u/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/< 0x1C0u/< 0x1BFu/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/== 7u/== 6u/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/0xFFFA71u, 1u/0xFFFA71u, 2u/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/0x40u);/0x41u);/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/0x32u) == 0u/0x32u) != 0u/
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/        sor1_life_take(player);//
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/    sor1_player_again(player);//
 * @mutant /sor1_player_fallen(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_player_fallen(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00358Cu, call, "sor1_player_fallen", 0u)
