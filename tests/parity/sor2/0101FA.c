/*
 * $0101FA sor2_duel_walls: no inputs; its caller reads no register it leaves. Off stage $0C
 * it does nothing; work RAM is compared.
 *
 * The duel route plays stage 0. The sweeps put player 1, player 2 and the
 * sixth item slot ($FFF980) at X $100, depth $B0 (inside stage $0C's
 * wall: $01022A pushes them) with +$49 and +$5E clear: on stage $0C
 * ($FFFC44 set) each is pushed; with the stage left at 0, none.
 *
 * @route duel
 * @every 1
 * @from 2000
 * @sweep FFFC22 0 0 --set8 FFFC44 00 --set8 FFFC45 0C --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 00 --set8 FFEF25 B0 --set8 FFEF49 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 00 --set8 FFF025 B0 --set8 FFF049 00 --set8 FFF05E 00 --set8 FFF05F 00 --set8 FFF9A0 01 --set8 FFF9A1 00 --set8 FFF9A4 00 --set8 FFF9A5 B0 --set8 FFF9C9 00 --set8 FFF9DE 00 --set8 FFF9DF 00
 * @sweep FFFC22 0 0 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFEF24 00 --set8 FFEF25 B0 --set8 FFEF49 00 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFF020 01 --set8 FFF021 00 --set8 FFF024 00 --set8 FFF025 B0 --set8 FFF049 00 --set8 FFF05E 00 --set8 FFF05F 00 --set8 FFF9A0 01 --set8 FFF9A1 00 --set8 FFF9A4 00 --set8 FFF9A5 B0 --set8 FFF9C9 00 --set8 FFF9DE 00 --set8 FFF9DF 00
 * @mutant s/if (sor2_r16(STAGE) != WALL_STAGE) return;//
 * @mutant s/WALL_STAGE = 0x0Cu/WALL_STAGE = 0x00u/
 * @mutant s/    sor2_duel_wall_push(WALL_PLAYER1);//
 * @mutant s/WALL_PLAYER1 + 0x100u/WALL_PLAYER1 + 0x80u/
 * @mutant s/WALL_ITEMS = 6u/WALL_ITEMS = 5u/
 * @mutant s/WALL_ITEM0 + 0x80u \* i/WALL_ITEM0 + 0x40u * i/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_duel_walls();
    return true;
}

SOR2_PARITY_ENTRY(0x0101FAu, call, "sor2_duel_walls", 0u)
