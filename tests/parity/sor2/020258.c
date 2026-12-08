/*
 * $020258 sor2_kind32_held_behind_state: kind $32 in A2, from its state
 * table (the pass reads no register it leaves); work RAM is compared.
 * No M2.2a route runs it (the state $0E that $01FC9E writes is the held
 * player's, A2 after its EXG, not kind $32's): 1p-kind32-idle-vault walks
 * into a kind $32 in Stage 8, jumps over it while holding it (a hold from
 * behind) and knees it. The sweeps knock it loose (+$48 bit 7), let the
 * holder (player 1, $FFEF00) be in state $1C with the grip at 0, and let
 * the holder no longer hold (its +$49 cleared), and set the grip to 0 with
 * the holder in state $1A (not kneeing, so the grip holds).
 *
 * @route 1p-kind32-idle-vault
 * @from 169600
 * @every 1
 * @sweep 48 0 0 --or8 48 80
 * @sweep C8 0 1 --set8 C8 00 --set8 FFEF00 00 --set8 FFEF01 1C
 * @sweep FFFC22 0 0 --set8 FFEF49 00
 * @sweep C8 0 0 --set8 FFEF00 00 --set8 FFEF01 1A
 * @mutant s/0x12u);/0x14u);/
 * @mutant s/BEHIND_LOOSE_ANIMS = 0x020282u/BEHIND_LOOSE_ANIMS = 0x02022Cu/
 * @mutant s/HOLDER_KNEES = 0x1Cu/HOLDER_KNEES = 0x1Au/
 * @mutant s/sor2_w16(self + OBJ_TIMER, 0x19u);//
 * @mutant s/if (sor2_r16(holder + OBJ_STATE) != HOLDER_KNEES) return;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_held_behind_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020258u, call, "sor2_kind32_held_behind_state", 2u)
