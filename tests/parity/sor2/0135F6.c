/*
 * $0135F6 sor2_kind38_jump_state: the enemy in A2, the dispatcher's D3.B
 * (for $004FB2). The dispatcher reads no register it leaves; work RAM is
 * compared. The sweeps take off (step 0) over X and Y offsets, end step 2
 * over X offsets, and end step 2 with the first player exactly $1C and
 * $1D away (both players placed, the target chosen anew: +$DC 0), with
 * the random state $FFFCDA 0 and $4000 (draws under $32 and not); they
 * take off (animation 0) with the player just above, level and below,
 * and with no player in play ($FFFF distances, bits $0F).
 *
 * @from 60400
 * @every 2
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 4A 00
 * @sweep 20 -48 48 --set8 CE 00 --set8 CF 02 --or8 1E 01 --set8 4A 00 --max 8
 * @sweep 24 -48 48 --step 4 --set8 CE 00 --set8 CF 00 --set8 4A 00 --max 8
 * @sweep FFEF20 0 1 --set8 CE 00 --set8 CF 02 --or8 1E 01 --set8 4A 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 1C --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --max 32
 * @sweep FFFCDA 0 16384 --step 16384 --set8 FFFCDA 00 --set8 FFFCDB 00 --set8 CE 00 --set8 CF 02 --or8 1E 01 --set8 4A 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 1C --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --max 32
 * @sweep FFEF24 -2 2 --set8 CE 00 --set8 CF 00 --set8 4A 00 --set8 0E 00 --set8 0F 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 24 01 --set8 25 00 --set8 FFEF20 01 --set8 FFEF21 40 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF020 04 --set8 FFF021 00 --set8 FFF024 01 --set8 FFF025 00 --max 16
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 4A 00 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 16
 * @mutant s/t.found ? t.dx : 0xFFFFu/t.found ? t.dx : 0xFFFEu/
 * @mutant s/t.found ? t.dy : 0xFFFFu/t.found ? t.dy : 0xFFFEu/
 * @mutant s/t.found ? t.dirs : 0x0Fu/t.found ? t.dirs : 0x0Cu/
 * @mutant s/JUMP_TIME = 0x29u/JUMP_TIME = 0x28u/
 * @mutant s/JUMP_RISE = 0xFFFB0000u/JUMP_RISE = 0xFFFC0000u/
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/NEAR = 0x1Cu/NEAR = 0x1Bu/
 * @mutant s/NEAR = 0x1Cu/NEAR = 0x1Du/
 * @mutant s/sor2_w16(self + OBJ_16, 1u);//
 * @mutant s/(dirs \& 1u) == 0u) vx/(dirs \& 1u) != 0u) vx/
 * @mutant s/(dirs \& 2u) == 0u) vy/(dirs \& 2u) != 0u) vy/
 * @mutant s/| (dirs \& 1u)))/| (dirs \& 3u)))/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 1u/
 * @mutant s/sor2_w16(self + OBJ_STEP, 2u);//
 * @mutant s/STATE_AGAIN_A = 0x24u/STATE_AGAIN_A = 0x26u/
 * @mutant s/STATE_AGAIN_B = 0x26u/STATE_AGAIN_B = 0x24u/
 * @mutant s/ANIM_AGAIN = 0x30u/ANIM_AGAIN = 0x32u/
 * @mutant s/STATE_STAND = 0x02u/STATE_STAND = 0x04u/
 * @mutant s/OBJ_HEIGHT) == 0u \&\& sor2_hold/OBJ_HEIGHT) != 0u \&\& sor2_hold/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_jump_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0135F6u, call, "sor2_kind38_jump_state", 2u)
