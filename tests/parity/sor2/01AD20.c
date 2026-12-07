/*
 * $01AD20 sor2_kind16_fight_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01A976 state $02), which reads no register
 * it leaves; work RAM and the sound requests are compared. Kinds $34 and
 * $36 sweep with +$34 at the item object $FFF700. The copies sweep frees
 * the enemy objects $FFF600 and $FFF500 (self may be one of them: then
 * $00E3B4 takes self and the copy is onto itself, the same on both
 * sides). The ride pickup ($00F736 found) is not swept: no sweep places
 * an item under it. Some sweeps put self and both players at Y $0100,
 * so the target is level. Kind $36's leap turns no speed (both are
 * 0), so no mutant checks leap_go's turn there. Not yet reached by
 * these sweeps, so no mutant checks them: kind $16's copies with +$32
 * bit 0 set (make_copy keeps it), and a successful item take ($01B1A8:
 * the level tests and states $34, $20).
 *
 * @from 33900
 * @every 6
 * @sweep CE 0 11 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep CE 0 11 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05 --max 32
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD FF --set8 FE FF --set8 DF 0A --max 24
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD 00 --set8 FE 00 --set8 DF 00 --max 16
 * @sweep 24 -30 30 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD FF --set8 FE FF --set8 DF 0A --max 24
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FFEF5F 08 --set8 FFF05F 08 --max 16
 * @sweep 20 -200 200 --step 4 --or8 32 01 --set8 C 00 --set8 D 34 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF FF --max 16
 * @sweep 20 -200 200 --step 4 --or8 32 01 --set8 C 00 --set8 D 34 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF 00 --set8 FFEF5F 08 --set8 FFF05F 08 --max 12
 * @sweep 20 -200 200 --step 4 --or8 32 01 --set8 C 00 --set8 D 36 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF FF --max 16
 * @sweep 20 -200 200 --step 4 --or8 32 01 --set8 C 00 --set8 D 36 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF 00 --set8 FFEF5F 08 --set8 FFF05F 08 --max 12
 * @sweep CE 0 11 --or8 32 01 --set8 C 00 --set8 D 34 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 16
 * @sweep CE 0 11 --or8 32 01 --set8 C 00 --set8 D 36 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 16
 * @sweep 20 -100 100 --step 10 --set8 FFEF49 00 --set8 FFF049 00 --max 32
 * @sweep 20 -100 100 --step 10 --or8 32 01 --set8 C 00 --set8 D 34 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 FFEF49 00 --set8 FFF049 00 --max 16
 * @sweep CE 0 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep CE 0 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 01 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 32
 * @sweep FFFC22 -40 40 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD FF --max 32
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 10 --max 32
 * @sweep 20 -240 240 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 20 --set8 50 00 --set8 51 00 --max 12
 * @sweep 24 -30 30 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 20 --set8 50 00 --set8 51 00 --max 48
 * @sweep 20 -120 120 --step 2 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 20 --set8 50 00 --set8 51 00 --max 16
 * @sweep 20 -160 160 --step 2 --or8 32 01 --set8 C 00 --set8 D 36 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 20 --set8 50 00 --set8 51 00 --max 12
 * @sweep 20 -60 60 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FFEF5F 08 --set8 FFF05F 08 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF500 00 --set8 FFF501 00 --max 16
 * @sweep 20 -80 80 --step 4 --or8 32 01 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FFEF5F 08 --set8 FFF05F 08 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF500 00 --set8 FFF501 00 --max 24
 * @sweep 20 -240 240 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 20 --set8 50 00 --set8 51 00 --set8 24 01 --set8 25 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --max 8
 * @sweep 20 -200 200 --step 4 --or8 32 01 --set8 C 00 --set8 D 34 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF FF --set8 FFEF5F 08 --set8 FFF05F 08 --set8 FFF600 00 --set8 FFF601 00 --set8 FFF500 00 --set8 FFF501 00 --max 12
 * @sweep 20 -120 120 --step 4 --or8 32 01 --set8 C 00 --set8 D 36 --set8 34 00 --set8 35 FF --set8 36 F7 --set8 37 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FF FF --set8 FFEF5F 08 --set8 FFF05F 08 --set8 FFEF0E 00 --set8 FFEF0F 24 --set8 FFF00E 00 --set8 FFF00F 24 --max 12
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD FF --set8 FE FF --set8 DF 0A --set8 FFF700 00 --set8 FFF701 00 --set8 24 01 --set8 25 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --max 16
 * @sweep 20 -200 200 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 50 00 --set8 51 00 --set8 FD FF --set8 FE FF --set8 DF 02 --set8 FFF700 00 --set8 FFF701 00 --set8 24 01 --set8 25 00 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFF024 01 --set8 FFF025 00 --max 12
 * @mutant s/STAND_OFF_16 = 0xA0u/STAND_OFF_16 = 0x90u/
 * @mutant s/STAND_OFF_HELD = 0x80u/STAND_OFF_HELD = 0x70u/
 * @mutant s/WALK_ANIM = 0x04u/WALK_ANIM = 0x06u/
 * @mutant s/BUSY_ANIM = 0x4Au/BUSY_ANIM = 0x48u/
 * @mutant s/CALL_SOUND = 0x0231u/CALL_SOUND = 0x0232u/
 * @mutant s/SWING_SOUND = 0x021Cu/SWING_SOUND = 0x021Du/
 * @mutant s/LEAP_SOUND = 0x074Du/LEAP_SOUND = 0x074Eu/
 * @mutant s/t.dist < 0x1Au/t.dist < 0x18u/
 * @mutant s/t.dist > 0xB8u/t.dist > 0xC8u/
 * @mutant s/t.dist > 0xC0u/t.dist > 0xB0u/
 * @mutant s/t->dy) < 0x1Au/t->dy) < 0x10u/
 * @mutant s/FORM_PIPE ? 0x64u : 0xC8u/FORM_PIPE ? 0x60u : 0xC8u/
 * @mutant s/FORM_PIPE ? 0x64u : 0xC8u/FORM_PIPE ? 0x64u : 0xB8u/
 * @mutant s/t.dx >= 0x38u/t.dx >= 0x30u/
 * @mutant s/if (t.dx < 0x2Eu) {/if (t.dx < 0x30u) {/
 * @mutant s/} else if (t.dx < 0x3Cu) {/} else if (t.dx < 0x40u) {/
 * @mutant s/^        if (t.dx < 0x3Cu) {/        if (t.dx < 0x38u) {/
 * @mutant s/t.dx < 0x46u/t.dx < 0x40u/
 * @mutant s/t.dx < 0x44u/t.dx < 0x40u/
 * @mutant s/t.dx < 0x64u/t.dx < 0x60u/
 * @mutant s/0xFFFC0000u, 0u, 0x5000u/0xFFFC0000u, 0u, 0x4000u/
 * @mutant s/leap(self, 0xFFFA0000u, 0u, 0u, 0x28u, 4u);/leap(self, 0xFFFA0000u, 0u, 0u, 0x20u, 4u);/
 * @mutant s/leap(self, 0xFFFA0000u, 0u, 0u/leap(self, 0xFFFB0000u, 0u, 0u/
 * @mutant s/finish_to(self, 0x38u, 0x42u, 0u);/finish_to(self, 0x38u, 0x40u, 0u);/
 * @mutant s/finish_to(self, 0x44u, 0x48u, 0u);/finish_to(self, 0x44u, 0x46u, 0u);/
 * @mutant s/finish_to(self, 0x32u, 0x36u, 0u);/finish_to(self, 0x32u, 0x34u, 0u);/
 * @mutant s/if (sor2_r16(self + OBJ_MOVE_D0) != 1u) {/if (sor2_r16(self + OBJ_MOVE_D0) != 2u) {/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D6, 0x10u);/sor2_w16(self + OBJ_MOVE_D6, 0x0Eu);/
 * @mutant s/sor2_random_below(0x14u) + 0x0Fu/sor2_random_below(0x14u) + 0x0Eu/
 * @mutant s/(uint16_t)(sor2_r16(copy + OBJ_50) - 2u)/(uint16_t)(sor2_r16(copy + OBJ_50) - 1u)/
 * @mutant s/sor2_w16(self + OBJ_50, 0x28u);/sor2_w16(self + OBJ_50, 0x20u);/
 * @mutant s/sor2_r16(t->target + OBJ_ANIM) >= 0x30u/sor2_r16(t->target + OBJ_ANIM) >= 0x20u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Au);/sor2_w16(self + OBJ_STATE, 0x2Cu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind16_fight_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01AD20u, call, "sor2_kind16_fight_state", 2u)
