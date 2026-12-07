/*
 * $00BD06 sor2_player_walk: the player in A2, its buttons in D7.W. Its
 * callers (the dispatchers $00B44E and $00B4CC) read no register or flag
 * it leaves; work RAM and the sound driver's port writes are compared.
 * Captures through a $02xx sound request (which polls the Z80 bus in
 * the driver) replay like the rest.
 *
 * It also checks $00541A, $00552C, $00ADB0 and $00ADC0, which return
 * past their caller and so have no spec of their own (their source and
 * mutants are in src/sor2/game/sor2_player_walk.c). The sweeps force:
 * +$59 (a taunt); a weapon carried (kind $46, and the object at $FFF980
 * as kinds $3E, $42, $46); +$48 bit 4 (holding an enemy) for kinds 0-6;
 * a hit (+$49 bit 2, the hitter at $FFF100, damage $10) with health
 * from full to below 0, a knock-down (bits 4 and 6; the hitter's bits 4
 * and 5 set), kind 8 with and
 * without lives, a kind 0 hitter with bit 0 of its +$9B, and +$48 bit 0;
 * held (bit 4) and holding (bit 5, the object at $FFF100) both ways and
 * for every kind; the combo +$9C 0-6 at +$9E $0F and $0E; health and
 * +$5E for the jump; with D7 set (--setreg): the jump to the side
 * ($0840) for kinds 0-6 on the ground, the attack ($0010) holding for
 * kinds 0-6 (the throws' $02xx sounds), and with the weapons at $FFF980.
 * The special (B and C at once) and both left and right are not swept.
 *
 * @every 190
 * @sweep 59 0 0 --set8 59 01 --max 600
 * @sweep 38 0 0 --or8 32 01 --set8 38 00 --set8 39 46 --max 600
 * @sweep FFF98C 0 8 --step 4 --set8 FFF98C 00 --set8 FFF98D 3E --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F9 --set8 37 80 --max 600
 * @sweep 0C 0 6 --step 2 --or8 48 10 --set8 0C 00 --set8 0D 00 --max 600
 * @sweep 80 -128 0 --step 8 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10
 * @sweep 80 -128 0 --step 32 --or8 49 54 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10 --or8 FFF149 30
 * @sweep 80 -128 0 --step 16 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 0D 08
 * @sweep 80 -128 0 --step 16 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 0D 08 --set8 82 00 --set8 83 00
 * @sweep 48 0 16 --step 16 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 FFF10C 00 --set8 FFF10D 00 --or8 FFF19B 01
 * @sweep 80 0 0 --or8 48 01 --or8 49 04 --max 600
 * @sweep 0E 0 1 --or8 49 10 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --max 600
 * @sweep 0E 0 1 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --max 600
 * @sweep 0C 0 6 --step 2 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --set8 0C 00 --set8 0D 00
 * @sweep 9C 0 6 --step 2 --set8 9C 00 --set8 9D 00 --set8 9E 0F --max 600
 * @sweep 9C 0 6 --step 2 --set8 9C 00 --set8 9D 00 --set8 9E 0E --max 600
 * @sweep 80 -120 0 --step 8 --max 600
 * @sweep 5E 0 1 --max 600
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 5E 00 --set8 5F 00 --set8 80 00 --set8 81 20 --setreg D7 0840 --max 600
 * @sweep 0C 0 6 --step 2 --or8 48 10 --set8 0C 00 --set8 0D 00 --setreg D7 0010 --max 600
 * @sweep FFF98C 0 8 --step 4 --set8 FFF98C 00 --set8 FFF98D 3E --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F9 --set8 37 80 --setreg D7 0010 --max 600
 * @mutant s/if ((f \& 0x04u) == 0u) return false;/if ((f \& 0x08u) == 0u) return false;/
 * @mutant s/OBJ_KIND) <= 6u/OBJ_KIND) <= 8u/
 * @mutant s/+ 0x68u/+ 0x60u/
 * @mutant s/anim = (uint16_t)(anim + 2u)/anim = (uint16_t)(anim + 4u)/
 * @mutant s/sor2_w16(self + OBJ_92, 2u)/sor2_w16(self + OBJ_92, 1u)/
 * @mutant s/clear_bit8(hitter + OBJ_FLAGS_49, 0x20u)/clear_bit8(hitter + OBJ_FLAGS_49, 0x10u)/
 * @mutant s/(sor2_r8(hitter + OBJ_9B) \& 0x01u) != 0u/(sor2_r8(hitter + OBJ_9B) \& 0x02u) != 0u/
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_48) \& 0x01u) != 0u) return true;//
 * @mutant s/anim_with(self, 0x0Cu)/anim_with(self, 0x0Du)/
 * @mutant s/offsets = THROW_X_AWAY/offsets = THROW_X_FACING/
 * @mutant s/sor2_r16(held + OBJ_Y) + 1u/sor2_r16(held + OBJ_Y) + 2u/
 * @mutant s/(uint8_t)(timer - 1u)/(uint8_t)(timer - 2u)/
 * @mutant s/OBJ_TIMER) >= 0x0Eu/OBJ_TIMER) >= 0x0Fu/
 * @mutant s/sor2_r16(self + OBJ_WEAPON) == 0x46u/sor2_r16(self + OBJ_WEAPON) == 0x44u/
 * @mutant s/anim == 0x56u/anim == 0x54u/
 * @mutant s/throw_sound\[3\] = {0x0434u/throw_sound[3] = {0x0433u/
 * @mutant s/0x00034000u);/0x00030000u);/
 * @mutant s/sor2_w16(self + OBJ_ANIM, 0x51u)/sor2_w16(self + OBJ_ANIM, 0x50u)/
 * @mutant s/sor2_r16(self + OBJ_HEIGHT) != 0u || //
 * @mutant s/OBJ_HEALTH) <= 8u/OBJ_HEALTH) <= 0x20u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x24u)/sor2_w16(self + OBJ_STATE, 0x26u)/
 * @mutant s/OBJ_KIND)) << 8;/OBJ_KIND)) << 7;/
 * @mutant s/- half);/+ half);/
 * @mutant s/if (sor2_r8(self + OBJ_59) != 0u)/if (sor2_r8(self + OBJ_59) == 0x02u)/
 * @mutant s/sor2_sound_request(0x0229u)/sor2_sound_request(0x0228u)/
 * @mutant s/sor2_sound_request(0x0226u)/sor2_sound_request(0x0227u)/
 * @mutant s/sor2_sound_request(0x022Au);/sor2_sound_request(0x022Bu);/
 * @mutant s/table32(JUMP_SPEED_Y, (uint16_t)(sor2_r16(self + OBJ_KIND) \* 2u))/table32(JUMP_SPEED_Y, 0u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x28u);/sor2_w16(self + OBJ_STATE, 0x2Au);/
 * @mutant s/0x0434u, 0x0216u, 0x0225u/0x0434u, 0x0217u, 0x0224u/
 * @mutant s/sor2_sound_request(0x021Cu);/sor2_sound_request(0x021Du);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_2A, 0x00050000u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_walk(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00BD06u, call, "sor2_player_walk", 2u)
