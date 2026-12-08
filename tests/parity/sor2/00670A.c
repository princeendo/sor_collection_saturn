/*
 * $00670A sor2_mode_menu: a main-loop mode handler with no inputs; its
 * caller reads no register it leaves. Replays run through the frame waits
 * to the return: work RAM, the port writes and the device reads, in order,
 * and the number of waits are compared.
 *
 * Sweeps: the set-up ($FFFC02 bit 7 clear, with $FFFBFF, the last byte
 * it clears, set), player 2's and player 1's
 * down, up, both, start and C, from lines 0 and 3 (the wraps), and with
 * $FFFC6D set.
 *
 * @from 1130
 * @every 1
 * @device-reads
 * @through-waits
 * @sweep FFFC22 0 0 --set8 FFFC02 0C --set8 FFFBFF 01
 * @sweep FFFC22 0 0 --set8 FFFC0B 02
 * @sweep FFFC22 0 0 --set8 FFFC0B 02 --set8 FFFC19 03
 * @sweep FFFC22 0 0 --set8 FFFC0B 01 --set8 FFFC19 01
 * @sweep FFFC22 0 0 --set8 FFFC0B 03 --set8 FFFC19 02
 * @sweep FFFC22 0 0 --set8 FFFC0B 80 --set8 FFFC19 02
 * @sweep FFFC22 0 0 --set8 FFFC0B 80 --set8 FFFC19 00
 * @sweep FFFC22 0 0 --set8 FFFC09 02 --set8 FFFC19 03
 * @sweep FFFC22 0 0 --set8 FFFC09 01 --set8 FFFC19 00
 * @sweep FFFC22 0 0 --set8 FFFC09 03 --set8 FFFC19 01
 * @sweep FFFC22 0 0 --set8 FFFC09 02 --set8 FFFC6D 01
 * @sweep FFFC22 0 0 --set8 FFFC09 01 --set8 FFFC6D 01 --set8 FFFC19 03
 * @sweep FFFC22 0 0 --set8 FFFC6D 01 --set8 FFFC19 02
 * @sweep FFFC22 0 0 --set8 FFFC09 20 --set8 FFFC19 01
 * @sweep FFFC22 0 0 --set8 FFFC09 80 --set8 FFFC19 03
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/TEXT_DIM = 0xA760u/TEXT_DIM = 0xA761u/
 * @mutant s/if (sor2_r16(CHOICE) != CHOICE_OPTIONS) sor2_w16(CHOICE, 0u);/if (sor2_r16(CHOICE) != CHOICE_OPTIONS) sor2_w16(CHOICE, 1u);/
 * @mutant s/TEXT_BATTLING = 0x007474u/TEXT_BATTLING = 0x00746Au/
 * @mutant s/\&\& sor2_r16(CHOICE) != 0u;/\&\& sor2_r16(CHOICE) == 0u;/
 * @mutant s/if (sor2_r16(CHOICE) >= 4u) sor2_w16(CHOICE, 1u);/if (sor2_r16(CHOICE) >= 4u) sor2_w16(CHOICE, 0u);/
 * @mutant s/if ((int16_t)sor2_r16(CHOICE) <= 0)/if ((int16_t)sor2_r16(CHOICE) < 0)/
 * @mutant s/(sor2_r16(CHOICE) + 2u)/(sor2_r16(CHOICE) + 1u)/
 * @mutant s/(sor2_r16(CHOICE) - 2u)/(sor2_r16(CHOICE) - 1u)/
 * @mutant s/            d0 = 0u;//
 * @mutant s/MODE_OPTIONS = 0x0010u/MODE_OPTIONS = 0x0018u/
 * @mutant s/sor2_wait_frames(0x3Bu);/sor2_wait_frames(0x3Au);/
 * @mutant s/(line << 4)/(line << 3)/
 * @mutant s/sor2_w8(0xFFFFFC17u, 0xFFu);/sor2_w8(0xFFFFFC17u, 0x00u);/
 * @mutant s/i < 0x340u/i < 0x33Fu/
 * @mutant s/sor2_sound_request(SOUND_DONE);/sor2_sound_request(2u);/
 * @mutant s/(sor2_r8(P1_PRESSED) \& 0xA0u) != 0u;/(sor2_r8(P1_PRESSED) \& 0x80u) != 0u;/
 * @mutant s/    sor2_stage_display(true);/    sor2_stage_display(false);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_mode_menu();
    return true;
}

SOR2_PARITY_ENTRY(0x00670Au, call, "sor2_mode_menu", 0u)
