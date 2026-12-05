/*
 * $0069BE sor2_select_screen: no inputs (a main-loop mode handler); its
 * caller reads no register it leaves. Replays run through the frame waits
 * to the return: work RAM, the port writes and the device reads (version,
 * Z80 bus grant) are compared, in order, and the number of waits. The
 * route plays a game for two; sweeps take a game for one ($FC18 = 0) and
 * player 2's and both players' choices. A duel ($FC18 = 2) is outside
 * the slice ($006B3A) and not swept.
 *
 * @from 1405
 * @every 1
 * @device-reads
 * @through-waits
 * @sweep FFFC18 -1 -1
 * @sweep FFFC18 0 0 --set8 FFF03A FF
 * @sweep FFFC18 0 0 --set8 FFF03A FF --set8 FFEF3A FF
 * @sweep FFFC18 -1 -1 --set8 FFEF3A FF
 * @sweep FFFC18 0 0 --set8 FFFC0B 80
 * @sweep FFFC18 -1 -1 --set8 FFF03A FF --set8 FFEF3A FF
 * @sweep FFFC18 0 0 --set8 FFFBFF 55
 * @mutant s/sor2_w16(P2, 0x0036u)/sor2_w16(P2, 0x0037u)/
 * @mutant s/0x90u, 0x0180u)/0x90u, 0x0181u)/
 * @mutant s/i < 0x2C0u; i++) sor2_w32/i < 0x2BFu; i++) sor2_w32/
 * @mutant s/0x9701u, 0x60000082u, 0x60000002u, 0x032BE0u)/0x9701u, 0x60000082u, 0x60000002u, 0x032BE2u)/
 * @mutant s/sor2_be16(regs + 4), 0x60000081u/0x9700u, 0x60000081u/
 * @mutant s/    display(true);/    display(false);/
 * @mutant s/sor2_w16(P1 + REC_KIND, 0x0002u)/sor2_w16(P1 + REC_KIND, 0x0004u)/
 * @mutant s/? 0x0074C2u : 0x0074E4u/? 0x0074E4u : 0x0074C2u/
 * @mutant s/sor2_wait_frames(0x3Bu)/sor2_wait_frames(0x3Au)/
 * @mutant s/MODE_STAGE = 0x0014u/MODE_STAGE = 0x0015u/
 * @mutant s/if (sor2_r16(GAME_MODE) != 0u) sor2_w16(P2 + 0x82u/sor2_w16(P2 + 0x82u/
 * @mutant s/sor2_vdp_ctrl32(0x7E800003u)/sor2_vdp_ctrl32(0x7E000003u)/
 * @mutant s/0x000Fu, 2u)/0x000Fu, 3u)/
 * @mutant s/if (sor2_r16(GAME_MODE) == 0u) {/if (sor2_r16(GAME_MODE) == 1u) {/
 * @mutant s/sor2_select_turn(P2, P1, sor2_r8(P2_PRESSED))/sor2_select_turn(P2, P1, sor2_r8(P1_PRESSED))/
 * @mutant s/\& sor2_r8(P2 + REC_CHOSEN)/| sor2_r8(P2 + REC_CHOSEN)/
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u)/if ((flags \& MODE_SET_UP) != 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_select_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x0069BEu, call, "sor2_select_screen", 0u)
