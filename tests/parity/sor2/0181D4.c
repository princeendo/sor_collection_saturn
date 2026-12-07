/*
 * $0181D4 sor2_kind34_slide_attack: the enemy in A2 and the dispatcher's D3.B,
 * from the enemy dispatcher ($00DDE6, table $01751C state $2C), which
 * reads no register it leaves.
 * Its $02xx sound requests poll the Z80 bus in the driver; those
 * captures replay like the rest, so the hit test and the slide's sound
 * after it have mutants.
 *
 * @from 43000
 * @every 1
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 01 --max 32
 * @sweep 4A 0 0 --set8 4A 02 --max 16
 * @mutant s/STATE_SLIDE_END = 0x22u/STATE_SLIDE_END = 0x24u/
 * @mutant s/if (wait == 0u)/if (wait == 1u)/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/sor2_w8(self + OBJ_PAUSE, (uint8_t)(pause - 1u));/sor2_w8(self + OBJ_PAUSE, 0u);/
 * @mutant s/SOUND_SLIDE = 0x0420u/SOUND_SLIDE = 0x0421u/
 * @mutant /^void sor2_kind34_slide_attack/,/^}/s/sor2_enemy_hit_test(self, d3);//
 * @mutant s/OBJ_FRAME) == 8u) sor2_sound_request/OBJ_FRAME) == 7u) sor2_sound_request/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_slide_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0181D4u, call, "sor2_kind34_slide_attack", 2u)
