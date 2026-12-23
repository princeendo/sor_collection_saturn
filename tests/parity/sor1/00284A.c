/*
 * $00284A sor1_state_thrown: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB84E 02 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 91 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 02 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 00 --set8 FFB851 00 --set8 FFB80A 03 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 04 --set8 FFB851 00 --set8 FFB80A 02 --set8 FFB81C FF --set8 FFB81D FF --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB856 00 --set8 FFB84B 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB934 06 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB830 90 --set8 FFB860 00 --set8 FFB858 04 --set8 FFB851 00 --set8 FFB80A 02 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 80 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0xFFE0u : 0x20u/0x20u : 0xFFE0u/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0xFFE0u : 0x20u/0xFFE1u : 0x20u/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0xFFE0u : 0x20u/0xFFE0u : 0x21u/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/    sor1_knocked_up(player);//
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0xFFFDu/0xFFFCu/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0x1Cu) & 0x8000u/0x1Eu) \& 0x8000u/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0x00038000u : 0xFFFC8000u/0xFFFC8000u : 0x00038000u/
 * @mutant /void thrown_off(uint32_t player/,/^}/s/0x45u, 1u/0x45u, 2u/
 * @mutant /void next_frame(uint32_t player/,/^}/s/+ 1u/+ 2u/
 * @mutant /void next_frame(uint32_t player/,/^}/s/0x51u, 1u/0x51u, 0u/
 * @mutant /sor1_state_thrown(uint32_t player/,/^}/s/    sor1_take_34(player);//
 * @mutant /sor1_state_thrown(uint32_t player/,/^}/s/0x4Eu)/0x4Du)/
 * @mutant /sor1_state_thrown(uint32_t player/,/^}/s/== 2u/== 1u/
 * @mutant /sor1_state_thrown(uint32_t player/,/^}/s/0x4Eu, 3u/0x4Eu, 4u/
 * @mutant /sor1_state_thrown(uint32_t player/,/^}/s/    next_frame(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_thrown(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00284Au, call, "sor1_state_thrown", 0u)
