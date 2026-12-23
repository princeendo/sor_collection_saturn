/*
 * $002A22 sor1_state_2a22: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB80A 00 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB80A 01 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB80A 02 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 01 --set8 FFB80A 03 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 02 --set8 FFB80A 00 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 02 --set8 FFB80A 01 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 02 --set8 FFB80A 02 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84E 02 --set8 FFB80A 03 --set8 FFB830 70 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB824 11 --set8 FFB825 11 --set8 FFB826 22 --set8 FFB827 22 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB858 00 --setreg A0 FFFFB800
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0x4Eu, 4u/0x4Eu, 5u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/frame != 2u/frame != 1u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/frame + 1u/frame + 2u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0x51u, 1u/0x51u, 0u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0x7Du, 5u/0x7Du, 4u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0xFFFDu/0xFFFCu/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/- 0x18u/- 0x19u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0x41u, 2u/0x41u, 3u/
 * @mutant /sor1_state_2a22(uint32_t player/,/^}/s/0x4Cu, 0u/0x4Cu, 1u/
 * @mutant s/0x30u) + 2u)/0x30u) + 4u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_2a22(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002A22u, call, "sor1_state_2a22", 0u)
