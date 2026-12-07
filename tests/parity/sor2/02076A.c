/*
 * $02076A sor2_kind50_after_throw_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $32's table $01F626), which reads no register
 * it leaves.
 *
 * @from 125440
 * @every 1
 * @sweep FFFC22 0 0 --or8 1E 01 --set8 48 00 --set8 49 80 --set8 B0 00 --set8 B1 00
 * @sweep FFFC22 0 0 --or8 1E 01 --set8 48 00 --set8 49 80 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00 --set8 B0 FF --set8 B1 FF --set8 B2 EF --set8 B3 00
 * @sweep FFFC22 0 0 --or8 48 80 --set8 49 80
 * @sweep FFFC22 0 0 --set8 0E 00 --set8 0F 12 --set8 48 00 --set8 49 90 --set8 1E 00
 * @mutant s/>= 0x12u \&\&/>= 0x14u \&\&/
 * @mutant s/set_anim(self, 0x3Eu);/set_anim(self, 0x3Cu);/
 * @mutant s/if (player == sor2_r32(self + OBJ_LAST_TARGET)) return;//
 * @mutant s/set_anim(self, 0x0Cu);/set_anim(self, 0x0Eu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind50_after_throw_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x02076Au, call, "sor2_kind50_after_throw_state", 2u)
