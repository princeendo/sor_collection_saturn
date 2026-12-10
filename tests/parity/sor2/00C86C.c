/*
 * $00C86C sor2_held_behind_state: the player in A2, held from behind by
 * +$8A, its buttons in D7.W. Its callers (the dispatchers $00B44E and
 * $00B4CC) read no register or flag it leaves (D7's low byte is cleared
 * for no later reader); work RAM is compared.
 *
 * The sweeps put the holder at $FFF100 and force: thrown (+$48 bit 7)
 * by holder kinds 0-$3A with a hit-stop to clear; a holder of kind $20;
 * the countdown +$3A at 0-2 with button 0 and 6; the holder's +$49 bit 5
 * both ways; a hit (+$49 bit 2).
 *
 * @every 3
 * @sweep FFF10C 0 58 --step 2 --or8 48 80 --set8 4A 03 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 FFF10C 00 --set8 FFF10D 00
 * @sweep 0E 0 1 --or8 48 80 --set8 0E 00 --set8 0F 00 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 FFF10C 00 --set8 FFF10D 02
 * @sweep 3A 0 2 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --or8 FFF149 20 --setreg D7 0001
 * @sweep 3A 0 2 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --or8 FFF149 20 --setreg D7 0040
 * @sweep 3A 0 2 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --or8 FFF149 20 --setreg D7 0080
 * @sweep FFF10C 30 34 --step 2 --set8 48 00 --set8 3A 00 --set8 3B 01 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 FFF10C 00 --set8 FFF10D 00 --or8 FFF149 20 --setreg D7 0010
 * @sweep FFF148 0 32 --step 32 --set8 48 00 --set8 3A 00 --set8 3B 05 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 FFF149 00 --setreg D7 0000
 * @sweep 80 0 0 --set8 48 00 --or8 49 04 --set8 3A 00 --set8 3B 05 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10 --or8 FFF149 20 --setreg D7 0000
 * @sweep 8C 0 0 --or8 48 80 --set8 4A 03 --set8 8A 00 --set8 8B 00 --set8 8C 00 --set8 8D 00 --set8 FF000C 00 --set8 FF000D 04 --set8 FF000E 00 --set8 FF000F 50
 * @sweep 3A 0 2 --set8 48 00 --set8 3A 00 --set8 3B 00 --set8 8A 00 --set8 8B 00 --set8 8C 00 --set8 8D 00 --set8 FF000C 00 --set8 FF000D 20 --set8 FF0049 20 --setreg D7 0001
 * @mutant s/KIND_20 = 0x20u/KIND_20 = 0x22u/
 * @mutant s/d7 \&= 0x7Fu;/d7 \&= 0x3Fu;/
 * @mutant s/return n == 0u;/return n == 1u;/
 * @mutant s/holder8(self, OBJ_FLAGS_49) \& 0x20u/holder8(self, OBJ_FLAGS_49) \& 0x10u/
 * @mutant s/(void)sor2_hit_reaction(self);//
 * @mutant s/OBJ_FLAGS_48) \& 0x80u) == 0u) {/OBJ_FLAGS_48) \& 0x40u) == 0u) {/
 * @mutant s/start_thrown(self, 0x12u)/start_thrown(self, 0x13u)/
 * @mutant s/sor2_w8(self + OBJ_FREEZE, 0u);//
 * @mutant s/table16(BEHIND_ANIMS, start_thrown/table16(HELD_ANIMS, start_thrown/
 * @mutant s/BEHIND_ANIMS = 0x00C89Au/BEHIND_ANIMS = 0x00C89Cu/
 * @mutant s/(uint16_t)(facing(obj) | bits)/(uint16_t)(bits)/
 * @mutant s/return at < 0xFF0000u ? sor2_be16(sor2_data(at, 2u)) : sor2_r16(at);/return sor2_r16(at);/
 * @mutant s/return at < 0xFF0000u ? \*sor2_data(at, 1u) : sor2_r8(at);/return sor2_r8(at);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint16_t d6 = (uint16_t)in->d[6], d7 = (uint16_t)in->d[7];
    sor2_held_behind_state(in->a[2], &d6, &d7);
    /* D6.W and D7.W as the original leaves them (the walk-off's fade saves them). */
    return (uint16_t)ref->end.d[6] == d6 && (uint16_t)ref->end.d[7] == d7;
}

SOR2_PARITY_ENTRY(0x00C86Cu, call, "sor2_held_behind_state", 2u)
