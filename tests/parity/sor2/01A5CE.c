/*
 * $01A5CE sor2_kind20_hold_count: the enemy in A2. Its caller, the enemy
 * dispatcher's table, reads no register it leaves; work RAM and the
 * sound request's writes are compared.
 *
 * The sweeps: the count +$D0 run on; no longer holding (+$49 bit 5
 * clear); still holding (+$49 = $20) an object that is not held (+$86
 * pointed at player 1, $FFEF00, its +$49 cleared); hit (+$49 bit 2).
 *
 * The last sweep runs the count out (+$D0 = 1, holding +$49 = $A0, the
 * held object's +$49 = $90, +$DE = 0): both lose +$49 bit 7, +$DE bit 0,
 * Y speed $FFFC0000, state $2A and sound request $020D, which replays
 * since D-118 (device reads answered).
 *
 * @every 1
 * @from 102150
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 49 80
 * @sweep FFFC22 0 0 --set8 49 20 --set8 86 00 --set8 87 FF --set8 88 EF --set8 89 00 --set8 FFEF49 00
 * @sweep FFFC22 0 0 --or8 49 04
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 49 A0 --set8 DE 00 --set8 86 00 --set8 87 FF --set8 88 EF --set8 89 00 --set8 FFEF49 90
 * @mutant s/!bit8(held + OBJ_FLAGS_49, 0x10u)/!bit8(held + OBJ_FLAGS_49, 0x20u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/set_anim(self, 0x00u);/set_anim(self, 0x02u);/
 * @mutant s/clear8(self + OBJ_FLAGS_49, 0x20u);//
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/(uint16_t)(sor2_r16(self + OBJ_D0) - 1u)/(uint16_t)(sor2_r16(self + OBJ_D0) - 2u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Au);/sor2_w16(self + OBJ_STATE, 0x2Cu);/
 * @mutant s/sor2_sound_request(0x020Du);/sor2_sound_request(0x020Eu);/
 * @mutant s/0xFFFC0000u);/0xFFFD0000u);/
 * @mutant s/clear8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/clear8(held + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/or8(self + OBJ_DE, 0x01u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_hold_count(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A5CEu, call, "sor2_kind20_hold_count", 2u)
