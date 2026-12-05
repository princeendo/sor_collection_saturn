/*
 * $007EF6 sor2_player_next_area: the player in A2. Its callers restore
 * every register; work RAM and the VDP port writes are compared.
 *
 * The sweeps force: lives -2 to 1; stage $0E, areas 0-$0C (entry kinds
 * 2, 1, 3, 0, 4); every stage at area 0.
 *
 * @every 1
 * @sweep 82 -2 1 --set8 82 00 --set8 83 00
 * @sweep FFFC44 0 12 --step 2 --set8 FFFC44 00 --set8 FFFC45 00 --set8 FFFC42 00 --set8 FFFC43 0E
 * @sweep FFFC42 0 16 --step 2 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 00
 * @mutant s/(int16_t)sor2_r16(self + OBJ_LIVES) < 0) {$/(int16_t)sor2_r16(self + OBJ_LIVES) <= 0) {/
 * @mutant s/case 3u:/case 5u:/
 * @mutant s/p1 ? 0xFFD8u : 0xFFC8u/p1 ? 0xFFD8u : 0xFFD8u/
 * @mutant s/p1 ? 0xA8u : 0x98u/p1 ? 0xA8u : 0xA8u/
 * @mutant s/if (!p1) sor2_w16(self + OBJ_ANIM, 0u);//
 * @mutant s/sor2_w16(self + OBJ_ANIM, 1u);/sor2_w16(self + OBJ_ANIM, 2u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 3u);/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/p1 ? 0x50u : 0xF0u, 0xB8u/p1 ? 0x50u : 0xF0u, 0xB0u/
 * @mutant s/(int16_t)sor2_r16(AREA)), 2u)/(int16_t)sor2_r16(AREA) + 2), 2u)/
 * @mutant s/(AREA_ENTRIES + (int32_t)(int16_t)sor2_r16(STAGE))/(AREA_ENTRIES + 2 + (int32_t)(int16_t)sor2_r16(STAGE))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_next_area(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x007EF6u, call, "sor2_player_next_area", 2u)
