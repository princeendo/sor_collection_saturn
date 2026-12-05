/*
 * $013DAA sor2_enemy_approach: the enemy in A2. Its callers ($00DD76,
 * $010AF0 by their tables) read no register it leaves; work RAM is
 * compared.
 *
 * The sweeps: no strict target (the count +$DC run out, the players'
 * +$49 cleared); no player in play with move kind 0 and 1 (a count of 5;
 * other kinds go to $00F088, outside the slice); each move kind 0-10 with
 * the count +$D0 run out, so each decides anew; the long count (kind
 * $0A, +$DF 5, the players off the ground), and kind 9's second blow for
 * kind $0A; move kind 1 with the enemy's depth +$24 moved by -12 to 12
 * (the check's 7). Set 8 with +$32 bit 0 (state $22, $0141E2) is outside the
 * slice.
 *
 * No check: the grab ($01406E, with +$32 bit 0; never on Stage 1). Its
 * sound request $0423 makes the driver write a device, which the replay's
 * boundary does not run (a sweep forcing it fails on that alone), so the
 * +$32 bit 0 limits ($48) have no mutant.
 *
 * @every 25
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF49 00 --set8 FFF049 00
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 04 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 05 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 06 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 07 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 08 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 0D 0A --set8 DF 05 --set8 FFEF5E 01 --set8 FFF05E 01 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 0D 0A --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00
 * @sweep 24 -12 12 --set8 CE 00 --set8 CF 01
 * @mutant s/if (t.dist < 0x18u) {/if (t.dist < 0x20u) {/
 * @mutant s/t.dist > 0xC8u/t.dist > 0xD8u/
 * @mutant s/t.dist > 0xB8u/t.dist > 0xA8u/
 * @mutant s/if (t.dy > 7u || (sor2_r8/if (t.dy > 3u || (sor2_r8/
 * @mutant s/if (t.dx > 0x2Cu) {/if (t.dx > 0x20u) {/
 * @mutant s/sor2_r8(self + OBJ_GRAB_ODDS) < 5u/sor2_r8(self + OBJ_GRAB_ODDS) < 0x10u/
 * @mutant s/(draw(self, 0xFDu, 0xFCu) >> 1)/(draw(self, 0xFDu, 0xFCu) >> 2)/
 * @mutant s/sor2_random_below(3u) - 1u/sor2_random_below(3u) - 2u/
 * @mutant s/OBJ_SPEED, 0x18u/OBJ_SPEED, 0x19u/
 * @mutant s/draw(self, 0xE7u, 0xE6u)/draw(self, 0xE6u, 0xE7u)/
 * @mutant s/draw(self, 0xF5u, 0xF4u)/draw(self, 0xF4u, 0xF5u)/
 * @mutant s/set_anim(self, 0u);/set_anim(self, 2u);/
 * @mutant s/sor2_enemy_walk_step(self, 2u)/sor2_enemy_walk_step(self, 4u)/
 * @mutant s/t->dy <= 7u/t->dy <= 3u/
 * @mutant s/t->dx <= 0x2Cu/t->dx <= 0x20u/
 * @mutant s/sor2_enemy_way8(self) ^ 4u/sor2_enemy_way8(self) ^ 2u/
 * @mutant s/sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)/sor2_enemy_way8(self)/
 * @mutant s/(uint8_t)sor2_r16(self + OBJ_MOVE_D4)/(uint8_t)(sor2_r16(self + OBJ_MOVE_D4) + 1u)/
 * @mutant s/sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4))/sor2_enemy_stand_off(self, 0u)/
 * @mutant s/if (sor2_r16(self + OBJ_KIND) == 8u) {/if (sor2_r16(self + OBJ_KIND) == 0x0Au) {/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 9u);/sor2_w16(self + OBJ_MOVE, 0x0Au);/
 * @mutant s/attack(self, 0x1Au, 0x3Cu, 0x074Du)/attack(self, 0x1Au, 0x3Au, 0x074Du)/
 * @mutant s/sor2_enemy_stand_off(self, 0x60u)/sor2_enemy_stand_off(self, 0x50u)/
 * @mutant s/OBJ_SPEED, 0x0Cu/OBJ_SPEED, 0x0Du/
 * @mutant s/sor2_w16(self + OBJ_COUNT, 2u);/sor2_w16(self + OBJ_COUNT, 3u);/
 * @mutant s/(sor2_r8(self + OBJ_FLAGS_32) \& 1u) != 0u) {$/(sor2_r8(self + OBJ_FLAGS_32) \& 1u) == 0u) {/
 * @mutant s/move == 1u) {/move == 2u) {/
 * @mutant s/sor2_face_target_every8(self, t.dirs);/sor2_face_target_every8(self, 0u);/
 * @mutant s/if (sor2_hold_reaction(self)) return;/(void)sor2_hold_reaction(self);/
 * @mutant s/if (sor2_hit_reaction(self)) return;/(void)sor2_hit_reaction(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_approach(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x013DAAu, call, "sor2_enemy_approach", 2u)
