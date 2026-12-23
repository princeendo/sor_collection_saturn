/*
 * $002AF0 sor1_state_struck: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB841 01 --set8 FFB859 FF --set8 FFB860 0A --set8 FFB85E 12 --set8 FFB85F 34 --set8 FFB830 5E --set8 FFB858 00 --set8 FFB80D 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB841 02 --set8 FFB859 FF --set8 FFB860 0A --set8 FFB85E 12 --set8 FFB85F 34 --set8 FFB830 5E --set8 FFB858 00 --set8 FFB80D 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB841 01 --set8 FFB859 FF --set8 FFB860 0A --set8 FFB85E 12 --set8 FFB85F 34 --set8 FFB830 5F --set8 FFB858 00 --set8 FFB80D 01 --setreg A0 FFFFB800
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/    sor1_frame_step(player);//
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/0x41u/0x42u/
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/0xFDu/0xFFu/
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/0x60u, 0u/0x60u, 1u/
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/0x5Eu, 0u/0x5Eu, 1u/
 * @mutant /sor1_state_struck(uint32_t player/,/^}/s/player, 2u/player, 4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_struck(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002AF0u, call, "sor1_state_struck", 0u)
