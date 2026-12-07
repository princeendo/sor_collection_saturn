/*
 * $0172EA sor2_kind24_hop: the enemy in A2 and the dispatcher's D3.B, from
 * the enemy dispatcher ($00DDE6, table $016B6A state $18), which reads no
 * register it leaves.
 * Its $02xx sound requests take the Z80 bus in the driver: those
 * captures do not replay (@unreplayable). The FFEF24 8 9 sweep gives it
 * animation 4 (no attack box), so $004FB2 writes the D3.B that $00F234
 * leaves to +$28.
 *
 * @from 52600
 * @unreplayable
 * @every 1
 * @sweep 18 -1 1 --max 32
 * @sweep 5E -4 4 --set8 18 00 --set8 19 02 --max 32
 * @sweep FFEF24 -12 12 --step 2 --set8 18 00 --set8 19 02 --set8 5E FF --set8 00 00 --set8 01 18 --max 16
 * @sweep FFEF24 6 9 --set8 18 00 --set8 19 02 --set8 5E FF --set8 00 00 --set8 01 18 --set8 DC FF --set8 DD FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 03 --set8 FFF021 00 --set8 FFF024 03 --set8 FFF025 00 --set8 4A 00 --set8 1E 00 --max 32
 * @sweep FFEF24 8 9 --set8 18 00 --set8 19 02 --set8 5E FF --set8 00 00 --set8 01 18 --set8 DC FF --set8 DD FF --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 03 --set8 FFF021 00 --set8 FFF024 03 --set8 FFF025 00 --set8 4A 00 --set8 1E 00 --set8 0E 00 --set8 0F 04 --max 32
 * @sweep 4A 0 0 --set8 4A 02 --max 16
 * @mutant s/HOP_X = 0x00020000u/HOP_X = 0x00030000u/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x5000u/
 * @mutant s/HOP_RANGE_X = 0x6Eu/HOP_RANGE_X = 0x5Eu/
 * @mutant s/HOP_RANGE_Y = 0x07u/HOP_RANGE_Y = 0x08u/
 * @mutant s/STATE_HOP_AGAIN = 0x1Au/STATE_HOP_AGAIN = 0x1Cu/
 * @mutant s/== 0u) sor2_w32(self + OBJ_SPEED_2A, 0u - HOP_X)/!= 0u) sor2_w32(self + OBJ_SPEED_2A, 0u - HOP_X)/
 * @mutant s/sor2_w16(self + OBJ_ANIM_STEP, 1u);//
 * @mutant s/d3 = t.found ? (uint8_t)t.dy : 0xFFu;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_hop(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0172EAu, call, "sor2_kind24_hop", 2u)
