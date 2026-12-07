/*
 * $01CD88 sor2_kind14_throw_off: the enemy in A2, the dispatcher's D3.B.
 * The dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared. The throw (sounds $0220, $043D) reads the Z80
 * bus; since 2026-12-07 it replays and is compared, with the throw's
 * object set-up: the sweep links the item at $FFF700 (+$32 bit 0, +$34)
 * with the screen X at $80. No capture reaches the split ($01CD36, sound
 * $0214; the area move never clamps here): it is still unchecked, and
 * its mutants are left out.
 *
 * @every 1
 * @from 20170
 * @sweep FFFC22 0 0 --set8 20 00 --set8 21 80 --set8 FFFC22 00 --set8 FFFC23 00 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00 --max 32
 * @mutant s/x < 0x0008 || x > 0x0138/x < -0x0010 || x > 0x0138/
 * @mutant s/x < 0x0008 || x > 0x0138/x < 0x0008 || x > 0x0158/
 * @mutant s/faces_left(self) ? v : 0u - v/v/
 * @mutant s/    sor2_twin_hit_test(self, d3);//
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_sound_request(0x0220u);/sor2_sound_request(0x0221u);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_w16(self + OBJ_STATE, 0x003Au);/sor2_w16(self + OBJ_STATE, 0x003Cu);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/set_anim(self, 0x0044u);/set_anim(self, 0x0046u);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/(uint8_t)(linked \& ~0x01u)/(uint8_t)linked/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_w16(obj + OBJ_STATE, 0x0006u);/sor2_w16(obj + OBJ_STATE, 0x0008u);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_w16(obj + OBJ_ANIM, 0x0014u);/sor2_w16(obj + OBJ_ANIM, 0x0016u);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_w32(obj + OBJ_SPEED_X, 0xFFFE0000u);/sor2_w32(obj + OBJ_SPEED_X, 0xFFFD0000u);/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/uint32_t dx = 0xFFF00000u;/uint32_t dx = 0xFFE00000u;/
 * @mutant /^void sor2_kind14_throw_off/,/^}/s/sor2_w32(obj + OBJ_SPEED_5E, 0xFFB00000u);/sor2_w32(obj + OBJ_SPEED_5E, 0xFFA00000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_throw_off(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CD88u, call, "sor2_kind14_throw_off", 2u)
