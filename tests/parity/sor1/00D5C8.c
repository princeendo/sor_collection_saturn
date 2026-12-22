/*
 * $00D5C8 sor1_story_darken: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD130 00 --set8 FFD154 00 --set8 FFD155 00 --set8 FFD168 00 --set8 FFD169 00 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD130 01 --set8 FFD154 00 --set8 FFD155 01 --set8 FFD168 01 --set8 FFD169 01 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD130 01 --set8 FFD154 00 --set8 FFD155 02 --set8 FFD168 01 --set8 FFD169 01 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD130 01 --set8 FFD154 00 --set8 FFD155 03 --set8 FFD168 03 --set8 FFD169 02 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD130 01 --set8 FFD154 00 --set8 FFD155 03 --set8 FFD168 03 --set8 FFD169 01 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFD130 01 --set8 FFD154 00 --set8 FFD155 03 --set8 FFD168 03 --set8 FFD169 00 --set8 FFD101 00 --set8 FFD158 00 --set8 FFF420 0E --set8 FFF421 EE --set8 FFF422 0A --set8 FFF423 AA --set8 FFF424 02 --set8 FFF425 22 --set8 FFF462 0E --set8 FFF463 EE --setreg A0 FFFFD100
 * @mutant s/1u) | 1u);/1u) | 2u);/
 * @mutant s/0x68u, 1u/0x68u, 2u/
 * @mutant s/0x69u, 1u/0x69u, 2u/
 * @mutant s/0x10u);/0x11u);/
 * @mutant s/0x30u, 1u/0x30u, 2u/
 * @mutant s/0x58u, 1u/0x58u, 2u/
 * @mutant s/line, -2, 0u/line, -1, 0u/
 * @mutant s/line = 4u/line = 3u/
 * @mutant s/if (left != 0u) return;/;/
 * @mutant s/left != 0u ? left : sor1_r8(object + 0x68u)/left/
 * @mutant s/^    if (left != 0u) {$/    if (left != 77u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_darken(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D5C8u, call, "sor1_story_darken", 0u)
