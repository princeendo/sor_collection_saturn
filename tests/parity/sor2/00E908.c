/*
 * $00E908 sor2_enemy_hit_reel: the enemy in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 *
 * @every 46
 * @sweep 0E -2 2 --set8 0E 00 --set8 0F 12 --set8 49 10 --set8 48 00
 * @sweep FFFC22 0 0 --set8 48 80 --set8 49 00
 * @sweep FFFC22 0 0 --set8 48 00 --or8 1E 01 --set8 49 10 --set8 0E 00 --set8 0F 02
 * @sweep FFFC22 0 0 --set8 48 00 --or8 1E 01 --set8 49 00 --set8 0E 00 --set8 0F 03
 * @mutant s/>= 0x12u \&\& sor2_hold_reaction/>= 0x14u \&\& sor2_hold_reaction/
 * @mutant s/set_anim(self, 0x0Cu);/set_anim(self, 0x0Eu);/
 * @mutant s/if (!bit8(self + OBJ_FLAGS_49, 0x10u)) {/if (!bit8(self + OBJ_FLAGS_49, 0x20u)) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_hit_reel(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E908u, call, "sor2_enemy_hit_reel", 2u)
