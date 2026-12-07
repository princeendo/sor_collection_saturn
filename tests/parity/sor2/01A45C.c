/*
 * $01A45C sor2_kind20_landed_leap: the enemy in A2. Its caller, the enemy
 * dispatcher's table, reads no register it leaves; work RAM and the
 * sound request's writes are compared.
 *
 * The sweeps: the animation's end and not (+$1E bit 0); hit and held.
 *
 * @every 1
 * @from 90700
 * @sweep FFFC22 0 0 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 1E 00
 * @sweep FFFC22 0 0 --or8 49 04
 * @sweep FFFC22 0 0 --or8 49 10
 * @mutant s/OBJ_D0, 0x28u)/OBJ_D0, 0x20u)/
 * @mutant s/0x00010000u);/0x00018000u);/
 * @mutant s/0xFFF80000u);/0xFFF00000u);/
 * @mutant s/set_anim(self, 0x34u)/set_anim(self, 0x36u)/
 * @mutant s/OBJ_STATE, 0x16u)/OBJ_STATE, 0x14u)/
 * @mutant s/sor2_sound_request(0x043Bu)/sor2_sound_request(0x043Cu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_landed_leap(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A45Cu, call, "sor2_kind20_landed_leap", 2u)
