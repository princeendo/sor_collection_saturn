/*
 * $002174 sor1_state_jumping_armed: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB854 08 --set8 FFB855 10 --set8 FFB830 12 --set8 FFB858 00 --set8 FFB824 FF --set8 FFB825 FC --set8 FFB826 00 --set8 FFB827 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB809 28 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 04 --set8 FFB855 10 --set8 FFB830 12 --set8 FFB858 00 --set8 FFB824 FF --set8 FFB825 FC --set8 FFB826 00 --set8 FFB827 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB809 28 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB855 00 --set8 FFB830 12 --set8 FFB858 00 --set8 FFB824 FF --set8 FFB825 FC --set8 FFB826 00 --set8 FFB827 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB809 28 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB855 EF --set8 FFB830 13 --set8 FFB858 00 --set8 FFB824 FF --set8 FFB825 FC --set8 FFB826 00 --set8 FFB827 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB809 28 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB854 00 --set8 FFB855 10 --set8 FFB830 13 --set8 FFB858 00 --set8 FFB824 FF --set8 FFB825 FC --set8 FFB826 00 --set8 FFB827 00 --set8 FFB81C 00 --set8 FFB81D 00 --set8 FFB81E 00 --set8 FFB81F 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB809 28 --setreg A0 FFFFB800
 * @mutant /void jump_blow(uint32_t player/,/^}/s/0x10u) == 0u/0x10u) != 0u/
 * @mutant /void jump_blow(uint32_t player/,/^}/s/| 4u/| 0u/
 * @mutant /void jump_blow(uint32_t player/,/^}/s/0xFEu/0xFFu/
 * @mutant /void jump_blow(uint32_t player/,/^}/s/+ 4u/+ 2u/
 * @mutant /void jump_blow(uint32_t player/,/^}/s/    sor1_player_cry(player);//
 * @mutant /sor1_state_jumping(uint32_t player/,/^}/s/    sor1_gravity(player);//
 * @mutant /sor1_state_jumping(uint32_t player/,/^}/s/    sor1_jump_steer(player);//
 * @mutant /sor1_state_jumping(uint32_t player/,/^}/s/    jump_blow(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_jumping_armed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002174u, call, "sor1_state_jumping_armed", 0u)
