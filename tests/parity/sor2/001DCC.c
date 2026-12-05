/*
 * $001DCC sor2_enemy_bar: the player in A3, the VDP command in D1 and the
 * face tile in D2.W. Its caller $001DAE reads none of the registers it
 * leaves; work RAM and the port writes are compared.
 *
 * @every 450
 * @sweep FFFC22 0 0 --set8 00 00 --set8 01 34
 * @sweep FFFC22 0 0 --set8 9A 01
 * @sweep FFFC22 0 0 --set8 49 20
 * @sweep FFFC22 0 0 --set8 86 FF --set8 87 FF --set8 88 F0 --set8 89 00
 * @sweep FFFC22 0 0 --set8 86 00 --set8 87 00 --set8 88 00 --set8 89 00
 * @mutant s/>= 0x34u) return;/>= 0x35u) return;/
 * @mutant s/if (enemy == 0u) enemy = sor2_r32(player + OBJ_HELD_BY);//
 * @mutant s/enemy <= 0xFFFFF000u/enemy < 0xFFFFF000u/
 * @mutant s/sor2_w32(player + OBJ_HOLDING, 0u);//
 * @mutant s/OBJ_HOLD) \& 0x30u)/OBJ_HOLD) \& 0x10u)/
 * @mutant s/BAR_TIME = 0xB4u/BAR_TIME = 0xB3u/
 * @mutant s/OBJ_BAR_TIME) - 1u)/OBJ_BAR_TIME) - 2u)/
 * @mutant s/tiles += 0x00040000u/tiles += 0x00020000u/
 * @mutant s/+ 0x00100000u/+ 0x00080000u/
 * @mutant s/KIND_RECORDS = 0x006D22u/KIND_RECORDS = 0x006D26u/
 * @mutant s/OBJ_FLAGS) | 0x40u/OBJ_FLAGS) | 0x20u/
 * @mutant s/i < 17u/i < 16u/
 * @mutant s/- 0x00060000u/- 0x00050000u/
 * @mutant s/+ 0x007A0000u/+ 0x007B0000u/
 * @mutant s/sor2_w8(player + OBJ_BAR_UP, 0u);//
 * @mutant s/sor2_w16(enemy + OBJ_FACE, tile);//
 * @mutant s/LIVES_MARKS = 0x001EA6u/LIVES_MARKS = 0x001EAAu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_bar(in->a[3], in->d[1], (uint16_t)in->d[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x001DCCu, call, "sor2_enemy_bar", 3u)
