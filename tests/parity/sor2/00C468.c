/*
 * $00C468 sor2_combo_attack_state: the object in A2, the dispatcher's D3.B
 * (for $004CBE's $0048E6). Its callers (the state dispatch at $00B47A,
 * $00B516) read no register it leaves; work RAM and the sound driver's
 * port writes are compared. Captures through a $02xx sound request (the
 * hit test's, which polls the Z80 bus in the driver) replay like the
 * rest; the mark of a hit after it has its mutants. The sweeps force: the last frame with +$5A, a height
 * and +$48 bit 2 set; kind 6 in animation $4C/$4D in the air both ways,
 * landing on frames 3-10, and landed; and +$49 bit 1 with +$9F clear.
 *
 * @every 63
 * @sweep 5A 1 1 --or8 1E 01 --set8 5F 01 --or8 48 04
 * @sweep 0E 0 1 --set8 1E 00 --set8 0C 00 --set8 0D 06 --set8 0E 00 --set8 0F 4C --set8 18 00 --set8 19 03 --set8 48 00 --set8 5E FF --set8 5F F0 --set8 2E FF --set8 2F FF
 * @sweep 18 -3 4 --set8 1E 00 --set8 0C 00 --set8 0D 06 --set8 0E 00 --set8 0F 4C --set8 18 00 --set8 19 06 --set8 48 00 --set8 5E FF --set8 5F FF --set8 2E 00 --set8 2F 02
 * @sweep FFFC22 0 0 --set8 1E 00 --set8 0C 00 --set8 0D 06 --set8 0E 00 --set8 0F 4C --set8 18 00 --set8 19 03 --set8 48 04 --set8 5F 01
 * @sweep FFFC22 0 0 --set8 9F 00 --or8 49 02
 * @mutant /^void sor2_combo_attack_state/,/stand(self)/s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant /^void sor2_combo_attack_state/,/stand(self)/s/clear8(self + OBJ_FLAGS_48, 0x04u);//
 * @mutant /^void sor2_combo_attack_state/,/stand(self)/s/sor2_w16(self + OBJ_X_FINE, sor2_r16(self + OBJ_X_STEP));//
 * @mutant /^void sor2_combo_attack_state/,/stand(self)/s/sor2_w16(self + OBJ_X_STEP, 0u);//
 * @mutant /^void sor2_combo_attack_state/,/^}/s/sor2_r8(self + OBJ_COMBO_HIT) == 0u || /0 || /
 * @mutant /^void sor2_combo_attack_state/,/^}/s/ || combo == 6u/ || combo == 4u/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/combo + 2u/combo + 4u/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/kind == 4u \&\&/kind == 2u \&\&/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/== 0x1Fu/== 0x1Eu/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_16) == 1u/OBJ_16) == 2u/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/(uint16_t)(frame << 2)/(uint16_t)(frame << 1)/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/(sor2_r16(self + OBJ_ANIM) \& 1u) \* 2u/(sor2_r16(self + OBJ_ANIM) \& 1u) * 4u/
 * @mutant s/COMBO_STEPS = 0x00C572u/COMBO_STEPS = 0x00C574u/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_KIND) == 6u \&\&/OBJ_KIND) == 4u \&\&/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/>> 1) == 0x26u) {/>> 1) == 0x27u) {/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_FLAGS_48) \& 0x04u) != 0u) {/OBJ_FLAGS_48) \& 0x08u) != 0u) {/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/^            sor2_w32(self + OBJ_HEIGHT, 0u);$//
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_FRAME) <= 6) {/OBJ_FRAME) <= 5) {/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/^                land(self);$//
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_FACING) \& 0x01u) == 0u)/OBJ_FACING) \& 0x01u) != 0u)/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/if (sor2_hit_reaction(self)) return;//
 * @mutant /^void sor2_combo_attack_state/,/^}/s/sor2_hit_test(self, d3);//
 * @mutant /^void sor2_combo_attack_state/,/^}/s/sor2_w8(self + OBJ_COMBO_HIT, 0xFFu)/sor2_w8(self + OBJ_COMBO_HIT, 0x7Fu)/
 * @mutant /^void sor2_combo_attack_state/,/^}/s/OBJ_FLAGS_49) \& 0x02u) != 0u) sor2_w8/OBJ_FLAGS_49) \& 0x04u) != 0u) sor2_w8/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_combo_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C468u, call, "sor2_combo_attack_state", 2u)
