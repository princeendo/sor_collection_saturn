/*
 * $0007C8 sor2_pad_frame: no inputs. Its callers ($00093E, $023564) read
 * no register it leaves; work RAM is compared.
 *
 * @every 4
 * @sweep FFFC3F 0 0 --set8 FFFC3F 01
 * @sweep FFFC08 0 0 --set8 FFFC09 40 --set8 FFFC0B 0C
 * @sweep FFFD28 0 0 --set8 FFFD10 FF --set8 FFFD21 01 --set8 FFFD25 01 --set8 FFFD22 00 --set8 FFFD23 00 --set8 FFFD26 00 --set8 FFFD27 00
 * @mutant s/if (sor2_r8(PADS_FROZEN) != 0u) return;//
 * @mutant s/sor2_w16(GAME_PAD2, sor2_r16(PAD2));//
 * @mutant s/sor2_pad_player(PAD_TIMERS + 1u,/sor2_pad_player(PAD_TIMERS + 2u,/
 * @mutant s/sor2_r8(PAD2 + 1u), GAME_PAD2/sor2_r8(PAD2), GAME_PAD2/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_pad_frame();
    return true;
}

SOR2_PARITY_ENTRY(0x0007C8u, call, "sor2_pad_frame", 2u)
