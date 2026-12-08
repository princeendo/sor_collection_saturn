/*
 * $00C25E sor2_hit_reel_state: the object in A2 and the dispatcher's
 * buttons (D7.W). Its callers (the state dispatch at $00B47A, $00B516)
 * read no register it leaves; work RAM and the sound driver's port writes
 * are compared. Captures through a $02xx sound request (the jump's or
 * the hit reaction's, which poll the Z80 bus in the driver) replay like
 * the rest. The sweeps force: +$5A set; held and holding in
 * animation $12/$13; +$48 bit 6, and bit 7.
 *
 * @every 10
 * @sweep 5A 1 1
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 0E 00 --set8 0F 12
 * @sweep 0E 0 1 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --set8 0E 00 --set8 0F 12
 * @sweep FFFC22 0 0 --or8 48 40
 * @sweep FFFC22 0 0 --or8 48 80
 * @mutant /^void sor2_hit_reel_state/,/^}/s/sor2_w32(self + OBJ_X_STEP, 0u);//
 * @mutant /^void sor2_hit_reel_state/,/^}/s/if (sor2_special_if_able(self, buttons)) return;//
 * @mutant /^void sor2_hit_reel_state/,/^}/s/if (sor2_hit_reaction(self)) return;//
 * @mutant /^void sor2_hit_reel_state/,/^}/s/>= 0x12u/>= 0x14u/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/>= 0x12u/>= 0x10u/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/ \&\& sor2_hold_reaction(self)) return;/ \&\& false) return;/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/OBJ_FLAGS_48) \& 0x80u) == 0u/OBJ_FLAGS_48) \& 0x40u) == 0u/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/if (!last_frame(self)) return;//
 * @mutant /^void sor2_hit_reel_state/,/^}/s/OBJ_FLAGS_49) \& 0x10u) == 0u/OBJ_FLAGS_49) \& 0x20u) == 0u/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/set_anim(self, 0x0Cu);/set_anim(self, 0x0Eu);/
 * @mutant /^void sor2_hit_reel_state/,/^}/s/OBJ_STATE, 0x0Cu/OBJ_STATE, 0x0Eu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hit_reel_state(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C25Eu, call, "sor2_hit_reel_state", 2u)
