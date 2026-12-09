/*
 * $015950 sor2_electra_enter_d3: Electra in A2 and the dispatcher's D3.B,
 * from her state table (the pass hands the D3.B she leaves to the next
 * handler when +$DE bit 4 is set); work RAM, the sound request and D3.B
 * are compared.
 * Its jump-in path's sound request $0208 polls the Z80 bus in the
 * driver; those captures replay like the rest, so the jump-in ($016306)
 * has mutants, and sweeps set the low byte of +$CE to 2 and 3. The test
 * of a player within $40 across ($0162F8) has no mutant: no capture or
 * sweep has a player $41-$60 away (a reach of $60 passes).
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --max 16
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 03 --max 16
 * @mutant s/if (level > 6u) level = 6u;/if (level > 5u) level = 5u;/
 * @mutant s/level << 5/level << 4/
 * @mutant s/OBJ_STATE, 0x16u/OBJ_STATE, 0x14u/
 * @mutant s/0xFF000000u)/0xFE000000u)/
 * @mutant s/SOUND_JUMP = 0x0208u/SOUND_JUMP = 0x0209u/
 * @mutant /^static uint8_t jump_in/,/^}/s/set_anim(self, 0x32u);/set_anim(self, 0x34u);/
 * @mutant /^static uint8_t jump_in/,/^}/s/sor2_w16(self + OBJ_STATE, 0x1Eu);/sor2_w16(self + OBJ_STATE, 0x20u);/
 * @mutant /^static uint8_t jump_in/,/^}/s/clear_bit8(self + OBJ_TILES, 0x80u);//
 * @mutant /^static uint8_t jump_in/,/^}/s/(uint16_t)(t.dirs \& 1u) : 1u/(uint16_t)(~t.dirs \& 1u) : 1u/
 * @mutant /^uint8_t sor2_electra_enter_d3/,/^}/s/return sor2_target_d3(t);/return d3;/
 * @mutant /^static uint8_t jump_in/,/^}/s/return sor2_target_d3(t);/return 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_electra_enter_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x015950u, call, "sor2_electra_enter_d3", 2u)
