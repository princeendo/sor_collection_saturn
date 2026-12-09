/*
 * $00C0F2 sor2_jump_state: the object in A2, the dispatcher's D3.B (for
 * $004CBE's $0048E6) and its buttons (D7.W). D6.W is compared (the
 * line-up $008550 passes it to $008812 through $00B44E); work RAM and
 * the sound driver's port writes are compared, through sound requests
 * that read the Z80 or YM bus too (2026-12-07). Buttons come from --setreg D7. The
 * sweeps force: held and holding; the steering wait +$3A (-1 to 3) with
 * left or right held; the attack button with +$48 bit 1 already set; the X
 * speed at -2.0 + $4000 steering left; a landing with +$48 bits 1 and 5 in
 * each combination and +$44 set; and an air attack's box on frames 0-3
 * (animations $34, $38), whose hit sound $004CBE leaves in D7; and the
 * start of an air attack in the air (D7 bit 4 with +$48 bit 1 clear) for
 * kinds 0-6, without and with up (D7 bit 9) and steering: animation
 * $34/$38, the kind's sound ($0228, $0206, $0224, $0207), +$48 bits 1
 * and 5.
 *
 * @every 30
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00
 * @sweep 0E 0 1 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00
 * @sweep 3A 0 4 --set8 4A 00 --set8 48 00 --set8 3A 00 --set8 3B 00 --setreg D7 0C04
 * @sweep 3A 0 4 --set8 4A 00 --set8 48 00 --set8 3A 00 --set8 3B 00 --setreg D7 0408
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 02 --set8 0E 00 --set8 0F 34 --set8 3A 00 --set8 3B 00 --set8 5E FF --set8 5F F0 --set8 2E FF --set8 2F FE --set8 4B 00 --setreg D7 0010
 * @sweep 2A -1 1 --set8 4A 00 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 5E FF --set8 5F F0 --set8 2E FF --set8 2F FE --set8 2A FF --set8 2B FE --set8 2C 40 --set8 2D 00 --set8 4B 04 --setreg D7 0000
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 02 --set8 0E 00 --set8 0F 34 --set8 3A 00 --set8 3B 00 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 01 --set8 45 01 --set8 4B 04 --setreg D7 0000
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 22 --set8 0E 00 --set8 0F 34 --set8 3A 00 --set8 3B 00 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 01 --set8 45 01 --set8 4B 04 --setreg D7 0000
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 20 --set8 3A 00 --set8 3B 00 --set8 5E 00 --set8 5F 00 --set8 60 00 --set8 61 00 --set8 2E 00 --set8 2F 01 --set8 45 01 --set8 4B 08 --setreg D7 0000
 * @sweep 18 0 3 --set8 4A 00 --set8 48 02 --set8 3A 00 --set8 3B 05 --set8 0E 00 --set8 0F 34 --set8 18 00 --set8 19 00 --set8 4B 00 --setreg D7 0000
 * @sweep 18 0 3 --set8 4A 00 --set8 48 02 --set8 3A 00 --set8 3B 05 --set8 0E 00 --set8 0F 38 --set8 18 00 --set8 19 00 --set8 4B 00 --setreg D7 0C0C
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 4A 00 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 5E FF --set8 5F F0 --set8 2E FF --set8 2F FE --set8 4B 00 --setreg D7 0010
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 4A 00 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 5E FF --set8 5F F0 --set8 2E FF --set8 2F FE --set8 4B 08 --setreg D7 0210
 * @mutant /^void sor2_jump_state/,/^}/s/if (sor2_hit_reaction(self)) return;//
 * @mutant /^void sor2_jump_state/,/^}/s/if (sor2_hold_reaction(self)) return;//
 * @mutant /^void sor2_jump_state/,/^}/s/if (frozen(self)) return;//
 * @mutant /^void sor2_jump_state/,/^}/s/buttons = hit_test_d7(self, d3, buttons, d6);/sor2_hit_test(self, d3);/
 * @mutant s/return box.hit_sound != 0u ? box.hit_sound : d7;/return d7;/
 * @mutant /^void sor2_jump_state/,/^}/s/if (!last_frame(self)) return;/if (last_frame(self)) return;/
 * @mutant /^void sor2_jump_state/,/^}/s/^        clear8(self + OBJ_FLAGS_48, 0x04u);//
 * @mutant /^void sor2_jump_state/,/^}/s/OBJ_3A) - 1u/OBJ_3A) - 2u/
 * @mutant /^void sor2_jump_state/,/^}/s/if ((wait \& 0x8000u) == 0u) {/if (wait != 0u) {/
 * @mutant s/BTN_STEER = 0x000Cu/BTN_STEER = 0x0008u/
 * @mutant /^void sor2_jump_state/,/^}/s/(uint8_t)(buttons >> 8)/(uint8_t)buttons/
 * @mutant /^void sor2_jump_state/,/^}/s/set_anim(self, 0x1Eu);/set_anim(self, 0x1Cu);/
 * @mutant /^void sor2_jump_state/,/^}/s/sor2_w32(self + OBJ_DEPTH_SPEED, 0u);//
 * @mutant /^void sor2_jump_state/,/^}/s/if ((f \& 0x02u) == 0u) return;//
 * @mutant /^void sor2_jump_state/,/^}/s/(uint8_t)(f \& ~0x22u)/(uint8_t)(f \& ~0x02u)/
 * @mutant /^void sor2_jump_state/,/^}/s/if ((f \& 0x20u) != 0u) return;//
 * @mutant /^void sor2_jump_state/,/^}/s/OBJ_STEER) \& 0x0Cu) != 0u) {/OBJ_STEER) \& 0x08u) != 0u) {/
 * @mutant /^void sor2_jump_state/,/^}/s/if ((buttons \& BTN_ATTACK) != 0u \&\& /if (/
 * @mutant /^void sor2_jump_state/,/^}/s/ \&\& (sor2_r8(self + OBJ_FLAGS_48) \& 0x02u) == 0u) {/) {/
 * @mutant s/STEER_STEP = 0x4000u/STEER_STEP = 0x2000u/
 * @mutant s/STEER_MAX = 0x20000u/STEER_MAX = 0x1C000u/
 * @mutant /^void sor2_jump_state/,/^}/s/(int32_t)speed < (int32_t)STEER_MAX/(int32_t)speed <= (int32_t)STEER_MAX/
 * @mutant /^void sor2_jump_state/,/^}/s/(int32_t)speed > -(int32_t)STEER_MAX/(int32_t)speed >= -(int32_t)STEER_MAX/
 * @mutant /^void sor2_jump_state/,/^}/s/sor2_w32(self + OBJ_X_FINE, sor2_r32(self + OBJ_X_FINE) + speed);//
 * @mutant /^void sor2_jump_state/,/^}/s/} else if ((steer \& 0x04u) != 0u) {/} else if ((steer \& 0x04u) == 0u) {/
 * @mutant /^void sor2_jump_state/,/^}/s/if ((steer \& 0x08u) != 0u) {/if ((steer \& 0x0Cu) != 0u) {/
 * @mutant /^void sor2_jump_state/,/^}/s/or8(self + OBJ_FLAGS_48, 0x02u);/or8(self + OBJ_FLAGS_48, 0x01u);/
 * @mutant /^void sor2_jump_state/,/^}/s/set_anim(self, 0x34u);/set_anim(self, 0x36u);/
 * @mutant s/AIR_SOUNDS = 0x00C256u/AIR_SOUNDS = 0x00C258u/
 * @mutant /^void sor2_jump_state/,/^}/s/if ((buttons \& BTN_UP) != 0u) {/if ((buttons \& BTN_UP) == 0u) {/
 * @mutant /^void sor2_jump_state/,/^}/s/set_anim(self, 0x38u);/set_anim(self, 0x3Au);/
 * @mutant /^void sor2_jump_state/,/^}/s/(\*d6 \& 0xFF00u) | steer/(*d6 \& 0xFF00u) | 0x0Cu/
 * @mutant s/\*d6 = sor2_hit_test_d6(self, d3);/sor2_hit_test(self, d3);/
 * @mutant /^void sor2_jump_state/,/^}/s/| sor2_r8(self + OBJ_FLAGS_49));/| 0u);/
 * @mutant /^void sor2_jump_state/,/^}/s/        \*d6 = (uint16_t)((\*d6 \& 0xFF00u) | (sor2_r8(self + OBJ_STEER) \& 0x0Cu));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t d6 = (uint16_t)in->d[6];
    sor2_jump_state(in->a[2], (uint8_t)in->d[3], (uint16_t)in->d[7], &d6);
    return d6 == (uint16_t)ref->end.d[6];
}

SOR2_PARITY_ENTRY(0x00C0F2u, call, "sor2_jump_state", 2u)
