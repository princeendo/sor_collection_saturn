/*
 * $00CC48 sor2_hold_behind_state: the player in A2, holding the enemy
 * +$86 from behind, its buttons in D7.W. Its callers (the dispatchers
 * $00B44E and $00B4CC) read no register or flag it leaves; work RAM and
 * the sound driver's port writes are compared. Some sound requests read
 * the Z80 or YM bus (@unreplayable).
 *
 * No replay checks the throw back (button $10): its sound requests by
 * kind ($0215, $0206, $0227, $0207) are all $02xx, which the driver
 * always passes to the Z80 under a bus request ($0409C8), so the
 * reference cannot replay them. It was checked once on a cartridge copy
 * with $0409C8-$0409E7 made NOPs (and its checksum fixed): sweeps of D7
 * $0010 and $0410 for kinds 0-6 and both facings passed and its mutants
 * were rejected (that check found kind 6's X step the wrong way round).
 * Those mutants are not listed here.
 *
 * The sweeps set D7: button $40 with health 7-9; button $20 for kinds
 * 0-6; the hold's countdown +$3A to 0 toward either facing, and away;
 * the enemy let go (its +$49 bit 4, at $FFF100); a hit (+$49 bit 2).
 *
 * @every 4
 * @unreplayable
 * @sweep 80 0 2 --set8 80 00 --set8 81 07 --set8 3A 00 --set8 3B 05 --setreg D7 0040
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 2A 01 --set8 80 00 --set8 81 04 --setreg D7 9F60
 * @sweep 3A 0 2 --set8 3A 00 --set8 3B 00 --set8 0F 00 --setreg D7 0800
 * @sweep 3A 0 2 --set8 3A 00 --set8 3B 00 --set8 0F 01 --setreg D7 0400
 * @sweep 3A 0 2 --set8 3A 00 --set8 3B 00 --set8 0F 00 --setreg D7 0400
 * @sweep FFF148 0 16 --step 16 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --set8 FFF149 00 --set8 3A 00 --set8 3B 05 --setreg D7 0000
 * @sweep 80 0 0 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10 --set8 3A 00 --set8 3B 05 --setreg D7 0020
 * @mutant s/OBJ_FLAGS_49) \& 0x10u) == 0u) {/OBJ_FLAGS_49) \& 0x08u) == 0u) {/
 * @mutant s/    if (sor2_hit_reaction(self)) return;/    (void)sor2_hit_reaction(self);/
 * @mutant s/if (sor2_r16(self + OBJ_HEALTH) > 8u/if (sor2_r16(self + OBJ_HEALTH) > 9u/
 * @mutant s/\&\& (buttons \& BTN_40) != 0u) {/\&\& (buttons \& 0x80u) != 0u) {/
 * @mutant s/set_anim(self, 0x46u);/set_anim(self, 0x44u);/
 * @mutant s/OBJ_STATE, 0x24u)/OBJ_STATE, 0x25u)/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE0000u);/
 * @mutant s/clear8(enemy + OBJ_FLAGS_49, 0x10u);/clear8(enemy + OBJ_FLAGS_49, 0x08u);/
 * @mutant s/if ((buttons \& BTN_20) != 0u) {/if ((buttons \& 0x80u) != 0u) {/
 * @mutant s/if (!blow_22(self, enemy, buttons)) set_anim/if (blow_22(self, enemy, buttons)) set_anim/
 * @mutant s/set_anim(enemy, 0x0Cu)/set_anim(enemy, 0x0Eu)/
 * @mutant s/OBJ_STATE, 0x22u)/OBJ_STATE, 0x23u)/
 * @mutant s/clear8(enemy + OBJ_FLAGS_49, 0x80u);/clear8(enemy + OBJ_FLAGS_49, 0x40u);/
 * @mutant s/(uint8_t)(buttons >> 8)/(uint8_t)(buttons >> 7)/
 * @mutant s/sor2_w16(self + OBJ_3A, 4u);/sor2_w16(self + OBJ_3A, 3u);/
 * @mutant s/0xFFFC0000u/0xFFFE0000u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_2A, 0u);//
 * @mutant s/OBJ_HEIGHT, 0xFFC0u)/OBJ_HEIGHT, 0xFF80u)/
 * @mutant s/sor2_r32(enemy + OBJ_POS_X) - /sor2_r32(enemy + OBJ_POS_X) + /
 * @mutant s/if (toward(self, buttons)) {/if (!toward(self, buttons)) {/
 * @mutant s/TOWARD_BITS = 0x00CA24u/TOWARD_BITS = 0x00CA25u/
 * @mutant s/return n == 0u;/return n == 1u;/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x14u);/sor2_w16(self + OBJ_3A, 0x15u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hold_behind_state(in->a[2], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00CC48u, call, "sor2_hold_behind_state", 2u)
