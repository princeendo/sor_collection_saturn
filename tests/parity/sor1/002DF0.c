/*
 * $002DF0 sor1_state_go: the player A0, the state D0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 2
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 3
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 8
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 12
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 1A
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 FF --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 FD --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 00 --set8 FFB858 02 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFB858 02 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 04 --set8 FFB858 00 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 0A --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 4
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFB858 02 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 6
 * @sweep FFFF00 0 0 --set8 FFB830 01 --set8 FFB858 02 --set8 FFB85A 03 --set8 FFB85B 07 --set8 FFB860 00 --set8 FFB809 28 --setreg A0 FFFFB800 --setreg D0 8
 * @mutant s/!= state) {/!= 0xFFu) {/
 * @mutant s/player + 0x30u, state/player + 0x30u, 0u/
 * @mutant s/0x002F2Cu + state/0x002F2Du + state/
 * @mutant s/^        sor1_frame_time(player);//
 * @mutant s/^        sor1_state_speed(player);//
 * @mutant s/^        sor1_state_flags(player);//
 * @mutant s/flags \& 0xFDu/flags/
 * @mutant s/if ((flags \& 2u) != 0u) {/if ((flags \& 4u) != 0u) {/
 * @mutant s/player + 0x5Au/player + 0x5Bu/
 * @mutant s/0x0Du, sor1_r8(player + 0x5Bu/0x0Du, sor1_r8(player + 0x5Au/
 * @mutant s/^    sor1_weapon_animation(player);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_go(in->a[0], (uint8_t)in->d[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x002DF0u, call, "sor1_state_go", 0u)
