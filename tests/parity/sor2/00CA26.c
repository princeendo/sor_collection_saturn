/*
 * $00CA26 sor2_hold_front_state: the player in A2, holding the enemy
 * +$86 face to face, its buttons in D7.W. Its callers (the dispatchers
 * $00B44E and $00B4CC) read no register or flag it leaves; work RAM and
 * the sound driver's port writes are compared.
 *
 * The throws (throw_over, and kind 6's knee toward the facing) request
 * $02xx sounds ($0215, $0206, $0227, $0207, $022B), which the driver
 * passes to the Z80 under a bus request ($0409C8); those captures replay
 * and are compared like the rest, so the throws and their sound numbers
 * have sweeps (D7 $0810 facing right, $0410 facing left, kinds 0-6) and
 * mutants.
 *
 * The route seldom presses more than one button, so the sweeps set D7:
 * button $10 alone for kinds 0-6 (kind 4 throws) and away from the
 * facing; the hold's countdown +$3A to 0 both ways; button $20
 * for kinds 0-6 and both facings; button $40 with health 7-9, alone and
 * with left or right; the knee animations by +$72; the enemy let go (its
 * +$49 bit 4, at $FFF100); a hit (+$49 bit 2).
 *
 * @every 4
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 3A 00 --set8 3B 05 --setreg D7 0010
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 00 --set8 3A 00 --set8 3B 05 --setreg D7 0410
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 00 --set8 3A 00 --set8 3B 05 --setreg D7 0810
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 01 --set8 3A 00 --set8 3B 05 --setreg D7 0410
 * @sweep 3A 0 2 --set8 3A 00 --set8 3B 00 --set8 0F 01 --setreg D7 0400
 * @sweep 3A 0 2 --set8 3A 00 --set8 3B 00 --set8 0F 00 --setreg D7 0800
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 00 --set8 3A 00 --set8 3B 05 --setreg D7 0020
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 01 --set8 2A 01 --set8 3A 00 --set8 3B 05 --setreg D7 8520
 * @sweep 80 0 2 --set8 80 00 --set8 81 07 --set8 3A 00 --set8 3B 05 --setreg D7 0040
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 00 --set8 80 00 --set8 81 09 --set8 3A 00 --set8 3B 05 --setreg D7 0440
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 0F 00 --set8 80 00 --set8 81 09 --set8 3A 00 --set8 3B 05 --setreg D7 0840
 * @sweep 72 0 4 --step 2 --set8 72 00 --set8 73 00 --set8 0C 00 --set8 0D 06 --set8 3A 00 --set8 3B 05 --setreg D7 0010
 * @sweep FFF148 0 16 --step 16 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --set8 FFF149 00 --set8 3A 00 --set8 3B 05 --setreg D7 0000
 * @sweep 80 0 0 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10 --set8 3A 00 --set8 3B 05 --setreg D7 0010
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u) {/OBJ_FLAGS_49) \& 0x08u) == 0u) {/
 * @mutant s/    if (sor2_hit_reaction(self)) return;/    (void)sor2_hit_reaction(self);/
 * @mutant s/TOWARD_BITS = 0x00CA24u/TOWARD_BITS = 0x00CA25u/
 * @mutant s/(BTN_LEFT | BTN_RIGHT)) != 0u/(BTN_LEFT)) != 0u/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x14u);/sor2_w16(self + OBJ_3A, 0x15u);/
 * @mutant s/return n == 0u;/return n == 1u;/
 * @mutant s/KNEE_ANIMS = 0x00CB52u/KNEE_ANIMS = 0x00CB54u/
 * @mutant s/sor2_w16(self + OBJ_72, 4u);/sor2_w16(self + OBJ_72, 2u);/
 * @mutant s/clear8(enemy + OBJ_FLAGS_49, 0x80u);/clear8(enemy + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE0000u);/
 * @mutant s/OBJ_STATE, 0x2Au)/OBJ_STATE, 0x2Cu)/
 * @mutant s/or8(self + OBJ_9B, 0x01u);/or8(self + OBJ_9B, 0x02u);/
 * @mutant s/case 6u:/case 8u:/
 * @mutant s/OBJ_STATE, 0x22u)/OBJ_STATE, 0x23u)/
 * @mutant s/(uint8_t)(buttons >> 8)/(uint8_t)(buttons >> 7)/
 * @mutant s/sor2_w16(self + OBJ_3A, 4u);/sor2_w16(self + OBJ_3A, 3u);/
 * @mutant s/0xFFFC0000u/0xFFFE0000u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_2A, 0u);//
 * @mutant s/(uint16_t)(x - 8u)/(uint16_t)(x - 4u)/
 * @mutant s/: (uint16_t)(x + 8u)/: (uint16_t)(x + 4u)/
 * @mutant s/OBJ_HEIGHT, 0xFFC0u)/OBJ_HEIGHT, 0xFF80u)/
 * @mutant s/sor2_r32(enemy + OBJ_POS_X) - /sor2_r32(enemy + OBJ_POS_X) + /
 * @mutant s/OBJ_HEALTH) <= 8u/OBJ_HEALTH) <= 7u/
 * @mutant s/(buttons \& BTN_40) == 0u) return;/(buttons \& BTN_20) == 0u) return;/
 * @mutant s/sor2_w16(self + OBJ_ANIM, 1u);/sor2_w16(self + OBJ_ANIM, 0u);/
 * @mutant s/| 0x4Au))/| 0x4Cu))/
 * @mutant s/OBJ_STATE, 0x28u)/OBJ_STATE, 0x29u)/
 * @mutant s/kind(self) \* 2u)/kind(self) * 4u)/
 * @mutant s/set_anim(self, 0x46u);/set_anim(self, 0x44u);/
 * @mutant s/OBJ_STATE, 0x24u)/OBJ_STATE, 0x25u)/
 * @mutant s/clear8(enemy + OBJ_FLAGS_49, 0x10u);/clear8(enemy + OBJ_FLAGS_49, 0x08u);/
 * @mutant s/THROW_SOUNDS = 0x00CDAAu/THROW_SOUNDS = 0x00CDACu/
 * @mutant s/SOUND_KIND6 = 0x022Bu/SOUND_KIND6 = 0x022Au/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x1Eu);/sor2_w16(self + OBJ_STATE, 0x1Fu);/
 * @mutant /^static void throw_over/,/^}/s/or8(enemy + OBJ_FLAGS_48, 0x80u);/or8(enemy + OBJ_FLAGS_48, 0x40u);/
 * @mutant /^static void throw_over/,/^}/s/clear8(self + OBJ_FLAGS_49, 0x20u);//
 * @mutant /^static void throw_over/,/^}/s/clear8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/case 4u:/case 10u:/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hold_front_state(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00CA26u, call, "sor2_hold_front_state", 2u)
