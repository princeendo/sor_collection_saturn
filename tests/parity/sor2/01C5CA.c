/*
 * $01C5CA sor2_kind14_walk_state: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 * The sweeps run each move kind with its count run out (a decision), the
 * attack counts with the count at 0, the grab odds at their highest,
 * +$DE bit 0 set (cleared on entry), and
 * an item carried (+$32 bit 0, the item +$34 at $FFF700: a hit knocks
 * it off, $011BA2). A hit's reaction makes a sound request that reads the
 * Z80 bus in the driver; those captures replay and are compared since
 * 2026-12-07 (nothing follows the reaction here).
 * No capture decides on move kind 9 (no item, the target nearer than
 * $2C across and not within $1A): that decision has no check here and
 * its mutant is left out (move kind 9 itself is swept).
 *
 * @from 19000
 * @every 8
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 04 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 06 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 07 --set8 D0 00 --set8 D1 05 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0C --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00 --set8 FE FF --max 64
 * @sweep FFFC22 0 0 --or8 DE 01 --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00 --or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00 --max 64
 * @mutant s/(uint16_t)(sor2_random_below(0x14u) + 0x0Fu)/(uint16_t)(sor2_random_below(0x14u) + 0x10u)/
 * @mutant s/if (t.dist > 0xB8u) {/if (t.dist > 0xB0u) {/
 * @mutant s/if (t.dist < 0x1Au) {/if (t.dist < 0x10u) {/
 * @mutant s/} else if (t.dx < 0x38u) {/} else if (t.dx < 0x30u) {/
 * @mutant s/if (t.dx < 0x4Bu) {/if (t.dx < 0x40u) {/
 * @mutant s/(f \& 0x80u) != 0u \&\& t->dy <= 7u \&\& t->dx < 0x38u/(f \& 0x80u) != 0u \&\& t->dy <= 7u \&\& t->dx < 0x30u/
 * @mutant s/(void)sor2_enemy_walk_step(self, 2u);/(void)sor2_enemy_walk_step(self, 4u);/
 * @mutant s/sor2_enemy_stand_off(self, 0x50u)/sor2_enemy_stand_off(self, 0x98u)/
 * @mutant s/attack(self, 0x30u, 0x3Au, SOUND_SWING);/attack(self, 0x30u, 0x3Cu, SOUND_SWING);/
 * @mutant s/attack(self, 0x32u, 0x3Cu, SOUND_LUNGE);/attack(self, 0x30u, 0x3Cu, SOUND_LUNGE);/
 * @mutant s/swing(self, 0xFCu);/swing(self, 0xFDu);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u);/sor2_w16(self + OBJ_STATE, 0x18u);/
 * @mutant s/if ((f \& 0x10u) != 0u) {/if ((f \& 0x20u) != 0u) {/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0x003Cu);/sor2_w16(self + OBJ_MOVE_D0, 0x003Du);/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);/sor2_w16(self + OBJ_MOVE_D6, 0x0Du);/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) \& ~0x01u));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C5CAu, call, "sor2_kind14_walk_state", 2u)
