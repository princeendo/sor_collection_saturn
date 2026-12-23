/*
 * $003266 sor1_hold_begin: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 02 --set8 FFB908 01 --set8 FFB909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB810 01 --set8 FFB811 10 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB900 01 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 00 --set8 FFB810 01 --set8 FFB811 10 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 02 --set8 FFB908 01 --set8 FFB909 02 --set8 FFB810 01 --set8 FFB811 10 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 02 --set8 FFB908 00 --set8 FFB909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB900 01 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 01 --set8 FFB909 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 03 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 02 --set8 FFB908 01 --set8 FFB909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB900 01 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87C 02 --set8 FFB84B FF --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB808 01 --set8 FFB809 00 --set8 FFB908 00 --set8 FFB909 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB900 20 --set8 FFB97D 77 --set8 FFB830 02 --set8 FFB87D 66 --set8 FFB858 00 --setreg A0 FFFFB800
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/!= 3u/!= 2u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/0x7Fu/0xFFu/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/behind && //
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/< sor1_r16(player/<= sor1_r16(player/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/== 1u/!= 1u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/0x7Du, 5u/0x7Du, 4u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/0x7Du, 0u/0x7Du, 1u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/2u : 1u/1u : 2u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/0x66u : 0x60u/0x60u : 0x66u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/0x63u, 3u/0x63u, 2u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/(uint16_t)other/0u/
 * @mutant /sor1_hold_begin(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_hold_begin(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003266u, call, "sor1_hold_begin", 0u)
