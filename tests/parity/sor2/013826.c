/*
 * $013826 sor2_kind26_held_behind: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948 state $0E), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * Breaking free (+$CC below 0 while the holder is in state $1C) ends with
 * sound $022E, which polls the Z80 bus in the driver; it replays like
 * the rest. The sweep holds it by player 1 ($FFEF00, holding, state
 * $1C) with +$CC at 0, so it breaks free, and the mutants check that
 * path.
 *
 * @from 61600
 * @every 1
 * @sweep FFFC22 0 0 --set8 48 00 --set8 8A FF --set8 8B FF --set8 8C EF --set8 8D 00 --set8 FFEF00 00 --set8 FFEF01 1C --or8 FFEF49 20 --set8 CC 00 --max 16
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x12u);/sor2_w16(self + OBJ_STATE, 0x14u);/
 * @mutant s/THROWN_ANIMS = 0x013854u/THROWN_ANIMS = 0x013856u/
 * @mutant s/HOLDER_GRAB_STATE = 0x1Cu/HOLDER_GRAB_STATE = 0x1Eu/
 * @mutant s/OBJ_CC) - 1u)/OBJ_CC) - 2u)/
 * @mutant s/holder + OBJ_FLAGS_49) \& 0x20u/holder + OBJ_FLAGS_49) \& 0x10u/
 * @mutant s/BREAK_SOUND = 0x022Eu/BREAK_SOUND = 0x022Fu/
 * @mutant s/sor2_w16(self + OBJ_50, 0x28u);/sor2_w16(self + OBJ_50, 0x29u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 * @mutant s/set_anim(self, 0x40u);/set_anim(self, 0x42u);/
 * @mutant s/clear8(by + OBJ_FLAGS_49, 0x20u);//
 * @mutant s/clear8(self + OBJ_FLAGS_49, 0x10u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_held_behind(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013826u, call, "sor2_kind26_held_behind", 2u)
