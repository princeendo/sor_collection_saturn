/*
 * $00CF68 sor2_hold_turn_state: the player in A2, the buttons in D7.W
 * (state $2C), from the player dispatchers ($00B47A, $00B516), which read
 * no register it leaves; work RAM is compared. Its throw sound is a $02xx
 * request, which reads the Z80 bus in the driver; those captures replay
 * and are compared (2026-12-07). Sweeps: the animation's end (with +$53 bit 0
 * set: it stands; for each kind); frame +$16 = 1 (the touch test), facing
 * either way; the throw (frame +$18 = 3, kind 6, B: D7 $0010), facing
 * either way, and kind 4 with B.
 *
 * @every 1
 * @nohold-every 2
 * @sweep 1E 0 0 --or8 1E 01
 * @sweep 1E 0 0 --or8 1E 01 --or8 53 01
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --or8 1E 01
 * @sweep 16 0 0 --set8 1E 00 --set8 18 00 --set8 19 03 --set8 16 00 --set8 17 01 --setreg D7 0000
 * @sweep 16 0 0 --set8 1E 00 --set8 18 00 --set8 19 03 --set8 16 00 --set8 17 01 --or8 0F 01 --setreg D7 0000
 * @sweep 0C 6 6 --set8 0C 00 --set8 0D 00 --set8 1E 00 --set8 18 00 --set8 19 03 --set8 0F 00 --setreg D7 0010
 * @sweep 0C 6 6 --set8 0C 00 --set8 0D 00 --set8 1E 00 --set8 18 00 --set8 19 03 --or8 0F 01 --setreg D7 0010
 * @sweep 0C 4 4 --set8 0C 00 --set8 0D 00 --set8 1E 00 --set8 18 00 --set8 19 03 --setreg D7 0010
 * @mutant s/set_anim(self, 0x08u);/set_anim(self, 0x0Au);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x1Au);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x14u);/sor2_w16(self + OBJ_3A, 0x15u);/
 * @mutant s/if ((f53 \& 0x01u) != 0u) sor2_leap_done(self);/if ((f53 \& 0x02u) != 0u) sor2_leap_done(self);/
 * @mutant s/const uint32_t a3 = self < TOUCH_FIRST ? TOUCH_PAST : enemy;/const uint32_t a3 = enemy;/
 * @mutant s/if (sor2_r16(self + OBJ_FRAME_16) != 1u) return;/if (sor2_r16(self + OBJ_FRAME_16) != 2u) return;/
 * @mutant s/    sor2_w16(self + OBJ_SCREEN_X, keep);/    (void)keep;/
 * @mutant /^void sor2_hold_turn_state/,/^}/s/if (kind(self) == 6u \&\& /if (/
 * @mutant s/SOUND_TURN_THROW = 0x022Cu/SOUND_TURN_THROW = 0x022Du/
 * @mutant /^void sor2_hold_turn_state/,/^}/s/set_anim(self, 0x52u);/set_anim(self, 0x50u);/
 * @mutant /^void sor2_hold_turn_state/,/^}/s/sor2_w16(self + OBJ_STATE, 0x2Au);/sor2_w16(self + OBJ_STATE, 0x2Bu);/
 * @mutant /^void sor2_hold_turn_state/,/^}/s/clear8(self + OBJ_FLAGS_49, 0x20u);/clear8(self + OBJ_FLAGS_49, 0x10u);/
 * @mutant /^void sor2_hold_turn_state/,/^}/s/OBJ_POS_X) + hold_x(self, table, face ^ 1u)/OBJ_POS_X) + hold_x(self, table, face)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hold_turn_state(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00CF68u, call, "sor2_hold_turn_state", 2u)
