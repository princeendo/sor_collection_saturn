/*
 * $00E5CA sor2_spawn_position: X in D0, Y in D1. Its caller ($00E06E)
 * reads D0 and D1, both compared.
 *
 * @every 22
 * @sweep FFFC22 0 0 --setreg D1 0
 * @sweep FFFC22 0 0 --setreg D1 00008000
 * @sweep FFFC22 0 0 --setreg D1 0 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 04
 * @sweep FFFC22 0 0 --setreg D1 0 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep FFFC22 0 0 --setreg D1 0 --set8 FFEF00 00 --set8 FFEF01 32 --set8 FFF000 00 --set8 FFF001 31
 * @mutant s/if (y == 0u) {/if ((y >> 16) == 0u) {/
 * @mutant s/if (in_play(PLAYER1)) {/if (in_play(PLAYER2)) {/
 * @mutant s/sor2_r16(CAMERA_Y) + 0xC0u/sor2_r16(CAMERA_Y) + 0xB0u/
 * @mutant s/- sor2_r16(CAMERA_X)/+ sor2_r16(CAMERA_X)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_pos_t r = sor2_spawn_position(in->d[0], in->d[1]);
    return r.x == ref->end.d[0] && r.y == ref->end.d[1];
}

SOR2_PARITY_ENTRY(0x00E5CAu, call, "sor2_spawn_position", 0u)
