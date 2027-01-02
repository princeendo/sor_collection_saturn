/*
 * $01ED60 sor2_kind48_move_up_d3: the enemy in A2, D3.B, from the enemy
 * dispatcher ($00DDE6, table $01E674 state $1E), which hands the D3.B it
 * leaves to the next handler with +$DE bit 4 set; work RAM and D3.B are
 * compared. No USA route runs the throw at $01EDE4 ($01EE12, Japan only):
 * the second to fourth sweeps set its +$C4 = 0, step 1 and frame 3, with the
 * animation going on, at its end, and with no free item object; the last
 * three are its near misses (+$C4, step and frame).
 *
 * @from 126100
 * @every 1
 * @sweep 1E 0 0 --or8 1E 01 --max 16
 * @sweep FFFC22 0 0 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --set8 1E 1C --max 16
 * @sweep FFFC22 0 0 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --set8 1E 1D --max 16
 * @sweep FFFC22 0 0 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --set8 FFF701 20 --set8 FFF781 20 --set8 FFF801 20 --set8 FFF881 20 --set8 FFF901 20 --set8 FFF981 20 --max 4
 * @sweep C4 1 1 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --max 4
 * @sweep 16 -1 1 --step 2 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --max 4
 * @sweep 18 -1 1 --step 2 --set8 C4 00 --set8 C5 00 --set8 16 00 --set8 17 01 --set8 18 00 --set8 19 03 --setreg D3 5A --max 4
 * @mutant s/NEW_SLOT_CMD = 0x9Cu/NEW_SLOT_CMD = 0x9Du/
 * @mutant s/NEW_Y_STEP = 0x00100000u/NEW_Y_STEP = 0x00110000u/
 * @mutant s/NEW_TAG = 0x0550u/NEW_TAG = 0x0551u/
 * @mutant s/OBJ_WORDS = 0x80u/OBJ_WORDS = 0x7Fu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 * @mutant s/| 0x10u));/));/
 * @mutant s/DROP_X = 0x00200000u/DROP_X = 0x00210000u/
 * @mutant s/DROP_HEIGHT = 0xFFAD0000u/DROP_HEIGHT = 0xFFAE0000u/
 * @mutant s/DROP_ANIM = 0x3Au/DROP_ANIM = 0x3Cu/
 * @mutant s/DROP_SPEED = 0x00020000u/DROP_SPEED = 0x00030000u/
 * @mutant s/OBJ_TOUCHES, 1u)/OBJ_TOUCHES, 2u)/
 * @mutant s/d3 = DROP_STATE;//
 * @mutant s/sor2_r16(self + OBJ_ANIM_STEP) == 1u/sor2_r16(self + OBJ_ANIM_STEP) <= 2u/
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 3u/sor2_r16(self + OBJ_FRAME) >= 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind48_move_up_d3(in->a[2], (uint8_t)in->d[3]) == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01ED60u, call, "sor2_kind48_move_up_d3", 2u)
