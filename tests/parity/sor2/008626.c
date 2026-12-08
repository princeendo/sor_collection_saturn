/*
 * $008626 sor2_area_end_walk_out: the caller's D3.B. Its caller reads no
 * register it leaves. Replays run through the frame waits to the return
 * (the walk out, the effects and the fade); work RAM, the port writes and
 * the number of waits are compared. The D6/D7/A6 the fade saves at
 * $FFFC32-$FFFC39 are left out (@dead, D-121: nothing reads them).
 *
 * The captures come from the route 2p-stage2-walk-out (2p-ab-brawl's
 * first 22,500 ticks, then no buttons), whose one call is at tick 22559
 * (stage word $02, area $08) with both players in the walk state $02.
 * On 2p-ab-brawl itself player 2 is in a combo hit there ($14, $00C468).
 * Either way a player waits for its animation's last frame: the first
 * player at X $01E0 gets A from $0086EA and does its special ($24), on
 * 2p-ab-brawl the combo hit. The animation ($020DF4) stops at each new
 * frame until VBlank sends the player's tiles (clears bit 5 of +$1E,
 * $0004B2), which a plain through-waits replay never does, so the loop
 * never ended (w3h, w6a). @through-tiles does it at each wait, on both
 * sides; the reference then returns after 286 waits with the players at
 * X $02FD and $0281, as the route has them at tick 22810.
 *
 * The sweeps: player 1's health empty (it uses a life, $0083E8); player 2
 * out of the game (+$82 negative: $0086EA puts it at X $0280); both
 * players further left (X $0100, so more effect frames run before the
 * end).
 *
 * @route 2p-stage2-walk-out
 * @every 1
 * @from 22500
 * @through-waits
 * @through-tiles
 * @dead $FFFC32 $FFFC39
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00
 * @sweep FFFC22 0 0 --set8 FFF082 FF
 * @sweep FFFC22 0 0 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00
 * @mutant s/    (void)sor2_end_health();//
 * @mutant s/sor2_w8(WALK_DONE, 0u);/sor2_w8(WALK_DONE, 1u);/
 * @mutant s/sor2_w8(WALK_DONE2, 0u);/sor2_w8(WALK_DONE2, 1u);/
 * @mutant s/< 0x0280u || /< 0x0270u || /
 * @mutant s/>> 2);/>> 1);/
 * @mutant s/(uint8_t)(sx - sor2_data/(uint8_t)(sx + sor2_data/
 * @mutant s/>= 0x0100u) sor2_w16(o, 0u)/>= 0x00F0u) sor2_w16(o, 0u)/
 * @mutant s/        steps += 2u;//
 * @mutant s/EFFECT_COUNT = 13u/EFFECT_COUNT = 12u/
 * @mutant s/(PLAYER2 + 0x20u) < 0x0280u)/(PLAYER2 + 0x20u) < 0x0270u)/
 * @mutant s/(uint8_t)(sy + sor2_data(pulls + 1u/(uint8_t)(sy + sor2_data(pulls/
 * @mutant s/sor2_stage_walk_out(BUTTONS2, PLAYER2);/sor2_stage_walk_out(BUTTONS2, PLAYER1);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_end_walk_out((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x008626u, call, "sor2_area_end_walk_out", 2u)
