/*
 * $00EBB0 sor2_enemy_held_facing: the enemy in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @every 4
 * @sweep FFEF0E 76 82 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00 --set8 48 80 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFEF0C 00 --set8 FFEF0D 04
 * @sweep FFEF0E 78 82 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00 --set8 48 80 --set8 FFEF0E 00 --set8 FFEF0F 00 --set8 FFEF0C 00 --set8 FFEF0D 00
 * @mutant s/k == 4u \&\& holder_anim >= 0x4Eu/k == 4u \&\& holder_anim >= 0x4Fu/
 * @mutant s/start_thrown(self, 0x10u)/start_thrown(self, 0x11u)/
 * @mutant s/sor2_w8(self + OBJ_FREEZE, 0u);/sor2_w8(self + OBJ_FREEZE, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_held_facing(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00EBB0u, call, "sor2_enemy_held_facing", 2u)
