/*
 * $001FB0 sor1_state_walk: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 01 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 02 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 03 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 04 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 05 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 06 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 07 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 08 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 09 --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 0A --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 0B --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 0C --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 0D --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 0E --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 0F --set8 FFB855 00 --set8 FFB858 01 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 06 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 05 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 03 --set8 FFB850 00 --set8 FFB854 01 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 02 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 03 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 02 --set8 FFB84C 00 --set8 FFB84D 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 10 --set8 FFB855 20 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 20 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 02 --set8 FFB850 00 --set8 FFB854 00 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB80A 01 --set8 FFB80D 05 --set8 FFB830 08 --set8 FFB850 00 --set8 FFB854 09 --set8 FFB855 00 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB860 00 --set8 FFB87C 00 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB810 70 --set8 FFB811 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB847 01 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --setreg A0 FFFFB800
 * @mutant /uint8_t walk(/,/^}/s/flags | 1u/flags/
 * @mutant /uint8_t walk(/,/^}/s/flags \& 1u/flags \& 2u/
 * @mutant /uint8_t walk(/,/^}/s/flags | 2u/flags/
 * @mutant /uint8_t walk(/,/^}/s/sor1_r8(player + 0x0Au)/0x55u/
 * @mutant /uint8_t walk(/,/^}/s/sor1_r8(player + 0x0Du)/0x55u/
 * @mutant /uint8_t walk(/,/^}/s/pad \& 1u/pad \& 2u/
 * @mutant /uint8_t walk(/,/^}/s/pad \& 2u/pad \& 1u/
 * @mutant /uint8_t walk(/,/^}/s/10u : 14u/14u : 10u/
 * @mutant /uint8_t walk(/,/^}/s/0x30u) \& 1u/0x30u) \& 0u/
 * @mutant /uint8_t walk(/,/^}/s/8u : down/9u : down/
 * @mutant /uint8_t walk(/,/^}/s/12u : 6u/6u : 12u/
 * @mutant /uint8_t walk(/,/^}/s/== 4u/== 0x0Cu/
 * @mutant /^static void begin(/,/^}/s/sor1_hold_begin(player) || //
 * @mutant /^static void begin(/,/^}/s/sor1_back_blow(player) || //
 * @mutant /^static void begin(/,/^}/s/sor1_jump_begin(player) || //
 * @mutant /^static void begin(/,/^}/s/ || sor1_strike(player)//
 * @mutant /^static void begin(/,/^}/s/pad != 0u/pad == 0u/
 * @mutant /^static void begin(/,/^}/s/>= 6u/>= 5u/
 * @mutant /^static void begin(/,/^}/s/>= 6u/> 6u/
 * @mutant /^static void begin(/,/^}/s/player, 2u/player, 4u/
 * @mutant /sor1_state_walk(uint32_t player/,/^}/s/0x24u, 0u/0x24u, 1u/
 * @mutant /sor1_state_walk(uint32_t player/,/^}/s/    sor1_state_speed(player);//
 * @mutant /sor1_state_walk(uint32_t player/,/^}/s/    sor1_frame_step(player);//
 * @mutant /sor1_state_walk(uint32_t player/,/^}/s/    begin(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_walk(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x001FB0u, call, "sor1_state_walk", 0u)
