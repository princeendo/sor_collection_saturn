/*
 * $013180 sor2_kind38_hit: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $012948 state 4), which reads no register it leaves.
 * Sound $022E is a $02xx request, which reads the Z80 bus in the
 * driver; those captures replay and are compared since 2026-12-07. The
 * last two sweeps take the turn on the hitter (a new hitter kind with
 * +$C6 at 1 or 0: timer, animation, state, sound $022E).
 *
 * @from 60700
 * @every 1
 * @sweep C8 -1 1 --max 32
 * @sweep C8 1 1 --set8 C3 01 --set8 C6 05 --max 32
 * @sweep 1E 0 0 --or8 1E 01 --max 32
 * @sweep 48 0 0 --or8 48 80 --max 16
 * @sweep C8 1 1 --set8 C6 01 --max 32
 * @sweep C8 1 1 --set8 C6 00 --max 32
 * @mutant s/sor2_w8(self + OBJ_HITS, (uint8_t)(hits - 1u));//
 * @mutant s/sor2_w8(self + OBJ_C3, 0u);//
 * @mutant s/count = bit == 0u;/count = bit != 0u;/
 * @mutant s/sor2_w8(self + OBJ_HITTER_49, 0u);//
 * @mutant s/STATE_DOWN = 0x0Cu/STATE_DOWN = 0x0Eu/
 * @mutant s/sor2_w16(self + OBJ_WAIT, 0u);//
 * @mutant s/if (hits <= 1u) {/if (hits < 1u) {/
 * @mutant s/TURN_TIMER = 0x28u/TURN_TIMER = 0x29u/
 * @mutant s/ANIM_TURN = 0x40u/ANIM_TURN = 0x42u/
 * @mutant s/STATE_TURN = 0x22u/STATE_TURN = 0x24u/
 * @mutant s/SOUND_TURN = 0x022Eu/SOUND_TURN = 0x022Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_hit(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013180u, call, "sor2_kind38_hit", 2u)
