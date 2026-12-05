/*
 * $00581A sor2_logo_cycle: no inputs; its caller ($005756) reads no
 * register it leaves. Work RAM is compared. It runs on the boot logo,
 * before Stage 1; the plain captures take every step of the cycle. The
 * sweeps set the wait to 0 (a step this frame) with a negative offset,
 * and to $41 (bit 6 set, the sign clear after the count).
 *
 * @from 0
 * @every 1
 * @sweep FFFC06 0 0 --set8 FFFC16 00 --set8 FFFC06 80
 * @sweep FFFC06 0 0 --set8 FFFC16 41
 * @mutant s/if ((wait \& 0x80u) == 0u) return;/if ((wait \& 0x40u) == 0u) return;/
 * @mutant s/sor2_w8(CYCLE_WAIT, 1u)/sor2_w8(CYCLE_WAIT, 2u)/
 * @mutant s/if ((pos \& 0x8000u) != 0u) return;/if ((pos \& 0x4000u) != 0u) return;/
 * @mutant s/(uint16_t)(pos - 2u)/(uint16_t)(pos - 4u)/
 * @mutant s/CYCLE_COLOURS = 0x00584Cu/CYCLE_COLOURS = 0x00584Eu/
 * @mutant s/i < 11u; i++) sor2_w16/i < 10u; i++) sor2_w16/
 * @mutant s/    sor2_w8(PALETTE_DIRTY, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_logo_cycle();
    return true;
}

SOR2_PARITY_ENTRY(0x00581Au, call, "sor2_logo_cycle", 0u)
