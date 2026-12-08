/*
 * $008550 sor2_area_end_line_up: the caller's D3.B. Its caller reads no
 * register it leaves. The route calls it once (stage word $06, area
 * $08). Replays run through the frame waits to the return (the two
 * loops, the objects' bit and the fade); work RAM, the port writes and
 * the number of waits are compared.
 *
 * The plain replay (tick 54116) differs only in $FFFC32-$FFFC39, the
 * D6/D7/A6 the fade $008812 keeps (D-121): the D6.W the loop's last
 * callees leave; nothing reads them, so @dead leaves them out.
 *
 * In the route's capture the buttons reach nothing: player 1 is knocked
 * down (state $0A, $00C2B6) and player 2 in a leap attack (state $26,
 * $00B0AA), and both wait for their animation's end (+$1E bit 0), which
 * the per-frame animation sets outside these replays; $00B44E also holds
 * the timer +$50 at $78. The last two sweeps put both players in the
 * walk state ($02, $00BD06), where the buttons move them: as captured
 * (screen X $0830, both go left), and at world and screen X $0700 (both
 * go right). The x > target test cannot be >=: x = target has x & $0FF0
 * = target, which returns no button first.
 *
 * The other sweeps: player 1's health empty (it uses a life, $0083E8),
 * the players placed left and right of their marks (screen X $0700 and
 * $0800), $FFFCC9 cleared, and bit 3 of the camera X $FFFC1E set.
 *
 * @every 1
 * @from 54000
 * @through-waits
 * @dead $FFFC32 $FFFC39
 * @sweep FFFC22 0 0 --set8 FFEF80 00 --set8 FFEF81 00
 * @sweep FFFC22 0 0 --set8 FFEF02 08 --set8 FFEF03 00 --set8 FFF002 07 --set8 FFF003 00
 * @sweep FFFC22 0 0 --set8 FFFCC9 00
 * @sweep FFFC22 0 0 --set8 FFFCC9 00 --set8 FFEF02 08 --set8 FFEF03 00 --set8 FFF002 07 --set8 FFF003 00
 * @sweep FFFC22 0 0 --set8 FFFCC9 00 --set8 FFEF02 06 --set8 FFEF03 00 --set8 FFF002 09 --set8 FFF003 00
 * @sweep FFFC22 0 0 --or8 FFFC1E 08
 * @sweep FFFC22 0 0 --set8 FFEF01 02 --set8 FFF001 02
 * @sweep FFFC22 0 0 --set8 FFEF01 02 --set8 FFF001 02 --set8 FFEF02 07 --set8 FFEF03 00 --set8 FFEF20 07 --set8 FFEF21 00 --set8 FFF002 07 --set8 FFF003 00 --set8 FFF020 07 --set8 FFF021 00
 * @mutant s/    (void)sor2_end_health();//
 * @mutant s/i <= 0x78u/i <= 0x77u/
 * @mutant s/toward(PLAYER2, 0x07C0u)/toward(PLAYER2, 0x0780u)/
 * @mutant s/return x > target ? PAD_LEFT : PAD_RIGHT;/return x > target ? PAD_RIGHT : PAD_LEFT;/
 * @mutant s/PAD_LEFT = 0x0400u/PAD_LEFT = 0x0200u/
 * @mutant s/o < PLAYER1 + 14u \* 0x100u/o < PLAYER1 + 13u * 0x100u/
 * @mutant s/while (sor2_r16(CAMERA_X) != 0xFFF0u)/while (sor2_r16(CAMERA_X) != 0xFFF1u)/
 * @mutant s/sor2_w16(SCRIPT + 0x0Cu, 0x009Cu);/sor2_w16(SCRIPT + 0x0Cu, 0x009Du);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_end_line_up((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x008550u, call, "sor2_area_end_line_up", 2u)
