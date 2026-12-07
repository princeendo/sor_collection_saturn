/*
 * $01D34E sor2_kind14_spawn_shot: kind $14's shot, called by $01D30E
 * with the enemy in A2. Its caller reads no register it leaves; work RAM
 * (the shot object, the random seed) and the two sound requests ($0220,
 * $043D, run by the cartridge's driver on both sides) are compared. The
 * path where no item slot is free ($010F6C sets carry) is not checked:
 * no capture reaches it, and a sweep would have to fill every item slot.
 * Equivalent, so left out: $010FC8's Y offset (+$5E is written again
 * with the same $FFB50000), the animation's bit 0 from $011004 (cleared
 * and set again from self's +$0F), and so the mask $FFFE.
 *
 * @from 72790
 * @every 1
 * @mutant s/if (!slot.found) return;/if (slot.found) return;/
 * @mutant s/SHOT_KIND = 0x46u/SHOT_KIND = 0x47u/
 * @mutant s/SHOT_SPRITE = 0x024Au/SHOT_SPRITE = 0x024Bu/
 * @mutant s/sor2_w8(obj + OBJ_FLAGS_1E, 0x1Cu);/sor2_w8(obj + OBJ_FLAGS_1E, 0x1Du);/
 * @mutant s/sor2_w32(obj + OBJ_OWNER, self);/sor2_w32(obj + OBJ_OWNER, self + 2u);/
 * @mutant s/sor2_place_at_shadow(obj, self, 0xFFED0000u, 0xFFB50000u);/sor2_place_at_shadow(obj, self, 0xFFEE0000u, 0xFFB50000u);/
 * @mutant s/sor2_w16(obj + OBJ_STATE, 0x000Cu);/sor2_w16(obj + OBJ_STATE, 0x000Eu);/
 * @mutant s/i < 3u; i++) sor2_w16(obj + OBJ_BOX_66 + 2u \* i, 8u)/i < 3u; i++) sor2_w16(obj + OBJ_BOX_66 + 2u * i, 9u)/
 * @mutant s/sor2_w16(obj + OBJ_HEIGHT, 0x0010u);/sor2_w16(obj + OBJ_HEIGHT, 0x0011u);/
 * @mutant s/(uint32_t)sor2_random() - 0x8000u/(uint32_t)sor2_random() - 0x7000u/
 * @mutant s/sor2_w32(obj + OBJ_SPEED_Z, 0xFFFA0000u);/sor2_w32(obj + OBJ_SPEED_Z, 0xFFFB0000u);/
 * @mutant s/((uint32_t)sor2_random() >> 1) + 0x3000u/((uint32_t)sor2_random() >> 2) + 0x3000u/
 * @mutant s/((uint32_t)sor2_random() >> 1) + 0x3000u/((uint32_t)sor2_random() >> 1) + 0x3100u/
 * @mutant s/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) != 0u)/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) == 0u)/
 * @mutant s/sor2_w32(obj + OBJ_OFFSET_X, 0u);/sor2_w32(obj + OBJ_OFFSET_X, dx);/
 * @mutant s/sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X) + dx);/sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X) + dx + 0x10000u);/
 * @mutant s/sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);/sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx + 0x10000u);/
 * @mutant s/sor2_r32(obj + OBJ_SHADOW_Y) + 0x00500000u/sor2_r32(obj + OBJ_SHADOW_Y) + 0x00400000u/
 * @mutant s/sor2_w32(obj + OBJ_OFFSET_Y, 0xFFB50000u);/sor2_w32(obj + OBJ_OFFSET_Y, 0xFFB60000u);/
 * @mutant s/sor2_random_below(0x00C8u) + 0x50u/sor2_random_below(0x00C8u) + 0x51u/
 * @mutant s/sor2_random_below(0x00C8u) + 0x50u/sor2_random_below(0x00C9u) + 0x50u/
 * @mutant s/SOUND_SHOT = 0x0220u/SOUND_SHOT = 0x0221u/
 * @mutant s/SOUND_SHOT_VOICE = 0x043Du/SOUND_SHOT_VOICE = 0x043Eu/
 * @mutant s/SHOT_ANIM = 0x14u/SHOT_ANIM = 0x16u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_spawn_shot(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D34Eu, call, "sor2_kind14_spawn_shot", 2u)
