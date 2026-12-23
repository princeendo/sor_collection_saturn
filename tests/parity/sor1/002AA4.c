/*
 * $002AA4 sor1_state_held: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 7C --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB87D 05 --set8 FFB844 01 --set8 FFB809 28 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 7C --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB87D 00 --set8 FFB844 FF --set8 FFB809 28 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 7D --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB87D 00 --set8 FFB844 01 --set8 FFB809 2A --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 7C --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB87D 00 --set8 FFB844 FE --set8 FFB809 28 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 7C --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB87D 04 --set8 FFB844 01 --set8 FFB809 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/    sor1_take_34(player);//
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/== 5u/== 4u/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/player, 2u/player, 4u/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/0xFEu/0xFFu/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/flags & 1u/flags \& 2u/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/    sor1_knocked_up(player);//
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/0xFFFC8000u : 0x00038000u/0x00038000u : 0xFFFC8000u/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/9u) & 2u/9u) \& 1u/
 * @mutant /sor1_state_held(uint32_t player/,/^}/s/0x45u, 1u/0x45u, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_held(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002AA4u, call, "sor1_state_held", 0u)
