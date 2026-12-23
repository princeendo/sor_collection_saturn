/*
 * $00322A sor1_back_blow: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB854 10 --set8 FFB855 20 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 10 --set8 FFB855 20 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 10 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 10 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 00 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 00 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 10 --set8 FFB855 10 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 10 --set8 FFB855 10 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 20 --set8 FFB855 20 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 20 --set8 FFB855 20 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 20 --set8 FFB860 00 --set8 FFB850 00 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 30 --set8 FFB855 20 --set8 FFB860 09 --set8 FFB850 01 --set8 FFB830 02 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 10 --set8 FFB855 20 --set8 FFB860 00 --set8 FFB850 02 --set8 FFB830 03 --set8 FFB858 00 --setreg A0 FFFFB800
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/held & 0x10u/held \& 0x20u/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/pressed & 0x20u/pressed \& 0x40u/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/held & 0x20u) == 0u ||/held \& 0x20u) == 0u \&\&/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/pressed & 0x10u) == 0u/pressed \& 0x10u) != 0u/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/0x4Au :/0x4Cu :/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/: 0x20u/: 0x22u/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/== 1u ? 2u/== 0u ? 2u/
 * @mutant /sor1_back_blow(uint32_t player/,/^}/s/return true/return false/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_back_blow(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00322Au, call, "sor1_back_blow", 0u)
