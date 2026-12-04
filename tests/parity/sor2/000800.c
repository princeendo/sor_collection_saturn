/*
 * $000800 sor2_pad_player: the timers in A0, the pressed byte D0.B, the
 * pad copy A1 and the player A2. It leaves A0 one past the timers (its
 * TST.B (A0)+, on every path), which $0007C8 reads for player 2: compared.
 * Its callers read nothing else.
 *
 * @every 2
 * @sweep AE -2 2
 * @sweep 58 -1 1 --set8 58 3C
 * @sweep 58 0 0 --set8 58 3B --or8 FFFC6E 10 --or8 FFFC70 10
 * @sweep 58 0 0 --set8 58 3C --or8 FFFC6E 10 --or8 FFFC70 10
 * @sweep 58 0 0 --or8 FFFC6E 10 --or8 FFFC70 10 --or8 FFFC6F 20 --or8 FFFC71 20
 * @sweep FFFC60 0 0 --set8 FFFC60 80 --set8 FFFC61 81 --set8 FFFC62 80 --set8 FFFC63 01
 * @sweep FFFC60 0 0 --set8 FFFC60 00 --set8 FFFC61 01 --set8 FFFC62 00 --set8 FFFC63 81
 * @sweep AE 0 0 --setreg D0 40 --set8 AF 05
 * @sweep AE 0 0 --setreg D0 04 --set8 AF 05
 * @sweep AE 0 0 --setreg D0 08 --set8 AE 00 --set8 AF 01
 * @sweep AE 0 0 --setreg D0 08 --set8 AE 80 --set8 AF 00
 * @sweep FFFC60 0 0 --set8 FFFC60 00 --set8 FFFC61 00 --setreg D0 00 --or8 FFFC6F 40 --or8 FFFC71 40
 * @sweep 58 0 0 --set8 58 3C --set8 52 A5
 * @mutant s/if ((t \& 0x80u) != 0u) t = 0u;//
 * @mutant s/BUTTON_A = 0x40u/BUTTON_A = 0x20u/
 * @mutant s/A_BUFFER = 0x14u/A_BUFFER = 0x13u/
 * @mutant s/(uint8_t)(sor2_r8(pad + 1u) \& ~BUTTON_A)/sor2_r8(pad + 1u)/
 * @mutant s/if ((int16_t)tap <= 0)/if ((int16_t)tap < 0)/
 * @mutant s/if ((int16_t)tap <= 0)/if (tap == 0u)/
 * @mutant s/BUTTONS_LR = 0x0Cu/BUTTONS_LR = 0x08u/
 * @mutant s/if (sor2_r16(player + OBJ_TAP_TIMER) != 0u)/if (tap != 0u)/
 * @mutant s/TAP_WINDOW = 0x10u/TAP_WINDOW = 0x0Fu/
 * @mutant s/sor2_w8(player + OBJ_RUN_DIR, pressed);//
 * @mutant s/BUTTON_B = 0x10u/BUTTON_B = 0x20u/
 * @mutant s/>= HOLD_FULL)/> HOLD_FULL)/
 * @mutant s/if (held < HOLD_FULL)/if (held <= HOLD_FULL)/
 * @mutant s/BUTTONS_AC = 0x60u/BUTTONS_AC = 0x40u/
 * @mutant s/sor2_w8(release, A_BUFFER);//
 * @mutant s/if ((r \& 0x80u) != 0u) sor2_w8/if (r == 0u) sor2_w8/
 * @mutant s/sor2_w8(player + OBJ_RUN_DIR, sor2_r8(pad));//
 * @mutant s/const uint32_t release = timers + 2u;/const uint32_t release = timers + 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    sor2_pad_player(in->a[0], (uint8_t)in->d[0], in->a[1], in->a[2]);
    return ref->end.a[0] == in->a[0] + 1u;
}

SOR2_PARITY_ENTRY(0x000800u, call, "sor2_pad_player", 2u)
