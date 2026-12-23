/*
 * $003028 sor1_strike: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 00 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 EF --set8 FFB858 00 --set8 FFB859 00 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 00 --set8 FFB858 20 --set8 FFB859 00 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 00 --set8 FFB858 20 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 02 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 03 --set8 FFB85B 05 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 02 --set8 FFB859 01 --set8 FFB830 1A --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 1D --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 1C --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 1E --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 FE --set8 FFB830 02 --set8 FFB85D 1A --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 70 --set8 FFB811 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB858 00 --set8 FFB859 01 --set8 FFB830 02 --set8 FFB85D 18 --set8 FFB85A 00 --set8 FFB85B 00 --set8 FFB85C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 01 --set8 FFB919 00 --set8 FFB900 47 --set8 FFB860 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 10 70 --set8 11 00 --set8 30 18 --set8 55 00 --set8 58 20 --set8 59 00
 * @mutant /sor1_strike(uint32_t player/,/^}/s/flags & 0x20u/flags \& 0x40u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/flags & 0xDFu/flags/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/| 2u/| 0u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0x5Au, 1u/0x5Au, 2u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0x5Bu, 2u/0x5Bu, 1u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0x10u) == 0u/0x10u) != 0u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/if (sor1_pick_up(player)) return true;//
 * @mutant /sor1_strike(uint32_t player/,/^}/s/hit & 0xFEu/hit/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/hit & 1u/hit \& 2u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0xFDu/0xFFu/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0xFEu) + 2u/0xFFu) + 2u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0xFEu) + 2u/0xFEu) + 4u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/state >= 0x20u/state >= 0x1Eu/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0x5Cu, 0x10u/0x5Cu, 0x11u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/state = 0x18u/state = 0x1Au/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/0x5Du, state/0x5Du, 0u/
 * @mutant /sor1_strike(uint32_t player/,/^}/s/state_kept(player, state)/state_kept(player, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_strike(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003028u, call, "sor1_strike", 0u)
