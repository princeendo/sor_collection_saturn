/*
 * $0040A6 sor1_player_hold_off: the player A0; Z set only when $FFFA1A is clear.
 *
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 01 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 02 --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 5F --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 61 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 20 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 03 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 04 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 05 --set8 FFB860 0A --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB859 FD --set8 FFB810 02 --set8 FFB811 60 --set8 FFE002 01 --set8 FFE003 00 --set8 FFB830 02 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB84C 12 --set8 FFB84D 34 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/0xFFFA1Au) == 0u) return false/0xFFFA1Au) == 0u) return true/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/!= 0u || (/!= 0u \&\& (/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/0x59u) & 2u/0x59u) \& 4u/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/+ 0x160u/+ 0x161u/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/+ 0x160u/+ 0x15Fu/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/sor1_w16(player + 0x18u, height);//
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/    sor1_stop(player);//
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/< 4u/< 5u/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/< 4u/< 2u/
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/    sor1_stand(player);//
 * @mutant /sor1_player_hold_off(uint32_t player/,/^}/s/    sor1_player_clear(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_player_hold_off(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0040A6u, call, "sor1_player_hold_off", 0u)
