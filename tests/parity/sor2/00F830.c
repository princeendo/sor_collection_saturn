/*
 * $00F830 sor2_options_screen: a main-loop mode handler with no inputs;
 * its caller reads no register it leaves. Replays run through the frame
 * waits to the return: work RAM, the port writes and the device reads, in
 * order, and the number of waits are compared.
 *
 * The table's slot past line 6 ($00F914's words, which point into
 * $0165B2's code) is outside the slice: the cursor never leaves 0-6.
 *
 * Sweeps (each sets $FFFC02 bit 7 but the first three, and player 1's buttons
 * $FFFC09 with player 2's $FFFC0B clear): the set-up with player 2
 * holding A and B, and A, B and C, and with $FFFC26-$FFFC29 set (the
 * end of $FFFC1A-$FFFC29, which it clears); start; up from lines 0, 6 (the sixth
 * line passed over or not) and 3; down from 6 and 4; on each line its
 * buttons at the wraps (the difficulty's passed-over values, the lives'
 * two tops, music and effects past their gaps when played, the sixth
 * line at 6 and 7 stepped up).
 *
 * @route options
 * @from 1450
 * @every 1
 * @through-waits
 * @sweep FFFC22 0 0 --set8 FFFC02 10 --set8 FFFC0A 50
 * @sweep FFFC22 0 0 --set8 FFFC02 10 --set8 FFFC0A 70 --set8 FFFD0F 03
 * @sweep FFFC22 0 0 --set8 FFFC02 10 --set8 FFFC0A 50 --set8 FFFC26 12 --set8 FFFC29 34
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 80 --set8 FFFC0B 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 01 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 00 --set8 FFA903 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 01 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06 --set8 FFA903 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 01 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06 --set8 FFA903 01
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC0B 01 --set8 FFFC09 00 --set8 FFA900 00 --set8 FFA901 03
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 02 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 02 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 04 --set8 FFA903 00
 * @sweep FFFD04 0 10 --max 16 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 00 --set8 FFFD04 00 --set8 FFFD05 00 --set8 FFA903 00
 * @sweep FFFD04 0 10 --max 16 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 00 --set8 FFFD04 00 --set8 FFFD05 00 --set8 FFA903 00
 * @sweep FFFD04 0 10 --max 16 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 00 --set8 FFFD04 00 --set8 FFFD05 00 --set8 FFA903 01
 * @sweep FFFD04 0 10 --max 16 --or8 FFFC02 80 --set8 FFFC09 04 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 00 --set8 FFFD04 00 --set8 FFFD05 00 --set8 FFA903 01
 * @sweep FFFD06 0 9 --max 16 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 01 --set8 FFFD06 00 --set8 FFFD07 00 --set8 FFA903 00
 * @sweep FFFD06 0 9 --max 16 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 01 --set8 FFFD06 00 --set8 FFFD07 00 --set8 FFA903 01
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 01 --set8 FFFD06 00 --set8 FFFD07 00 --set8 FFA903 01
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 04 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 01 --set8 FFFD06 00 --set8 FFFD07 00 --set8 FFA903 00
 * @sweep FFFD08 0 26 --max 8 --or8 FFFC02 80 --set8 FFFC09 40 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 02 --set8 FFFD08 00 --set8 FFFD09 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 02 --set8 FFFD08 00 --set8 FFFD09 19
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 02 --set8 FFFD08 00 --set8 FFFD09 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 02 --set8 FFFD08 00 --set8 FFFD09 05
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 04 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 02 --set8 FFFD08 00 --set8 FFFD09 05
 * @sweep FFFD0A 0 50 --max 8 --or8 FFFC02 80 --set8 FFFC09 40 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 03 --set8 FFFD0A 00 --set8 FFFD0B 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 03 --set8 FFFD0A 00 --set8 FFFD0B 31
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 03 --set8 FFFD0A 00 --set8 FFFD0B 00
 * @sweep FFFD0C 0 53 --max 8 --or8 FFFC02 80 --set8 FFFC09 40 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 04 --set8 FFFD0C 00 --set8 FFFD0D 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 04 --set8 FFFD0C 00 --set8 FFFD0D 34
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 04 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 04 --set8 FFFD0C 00 --set8 FFFD0D 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 05 --set8 FFFD0E 00 --set8 FFFD0F 07
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 08 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 05 --set8 FFFD0E 00 --set8 FFFD0F 06
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 04 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 05 --set8 FFFD0E 00 --set8 FFFD0F 00
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 05 --set8 FFFD0E 00 --set8 FFFD0F 03
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 05 --set8 FFFD0E 00 --set8 FFFD0F 03
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 40 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 10 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06
 * @sweep FFFC22 0 0 --or8 FFFC02 80 --set8 FFFC09 20 --set8 FFFC0B 00 --set8 FFA900 00 --set8 FFA901 06
 * @mutant s/if ((flags \& MODE_SET_UP) == 0u) {/if ((flags \& MODE_SET_UP) != 0u) {/
 * @mutant s/MODE_MENU = 0x000Cu/MODE_MENU = 0x0010u/
 * @mutant s/sor2_wait_frames(3u);/sor2_wait_frames(2u);/
 * @mutant s/sor2_w16(CURSOR, LAST_LINE);/sor2_w16(CURSOR, 5u);/
 * @mutant s/if (sor2_r16(CURSOR) >= 7u) {/if (sor2_r16(CURSOR) >= 6u) {/
 * @mutant s/EXTRA_LINE = 5u/EXTRA_LINE = 4u/
 * @mutant s/SOUND_MOVE = 0x0437u/SOUND_MOVE = 0x0438u/
 * @mutant s/if (sor2_r16(LEVEL) > 0x0Au) sor2_w16(LEVEL, 0u);/if (sor2_r16(LEVEL) > 0x08u) sor2_w16(LEVEL, 0u);/
 * @mutant s/if (sor2_r16(LEVEL) != 0x0Au \&\& sor2_r16(LEVEL) != 0u) break;/if (sor2_r16(LEVEL) != 0u) break;/
 * @mutant s/if (sor2_r16(EXTRA) != 0u || g_sor2_all_levels) break;/if (sor2_r16(EXTRA) == 0u || g_sor2_all_levels) break;/
 * @mutant s/? 8u : 4u;/? 8u : 5u;/
 * @mutant s/? 8u : 4u;/? 7u : 4u;/
 * @mutant s/if (sor2_r16(at) > top) sor2_w16(at, 0u);/if (sor2_r16(at) >= top) sor2_w16(at, 0u);/
 * @mutant s/{0x19u, 0x31u, 0x34u}/{0x19u, 0x31u, 0x33u}/
 * @mutant s/{0x19u, 0x31u, 0x34u}/{0x18u, 0x31u, 0x34u}/
 * @mutant s/{0x19u, 0x31u, 0x34u}/{0x19u, 0x30u, 0x34u}/
 * @mutant s/if (v > 0x0Bu) {/if (v > 0x0Cu) {/
 * @mutant s/if (v > 0x0Fu) v/if (v > 0x10u) v/
 * @mutant s/if (v > 0x2Bu) {/if (v > 0x2Cu) {/
 * @mutant s/if (v > 0x34u) v/if (v > 0x33u) v/
 * @mutant s/v = (uint16_t)(v + 4u);/v = (uint16_t)(v + 3u);/
 * @mutant s/(v + 0x0420u)/(v + 0x0400u)/
 * @mutant s/(v + 0x0200u)/(v + 0x0201u)/
 * @mutant s/(v + 0x0100u)/(v + 0x0101u)/
 * @mutant s/sor2_wait_frames(7u);/sor2_wait_frames(6u);/
 * @mutant s/step(SIXTH, true, 7u);/step(SIXTH, true, 6u);/
 * @mutant s/} else if ((b \& BTN_B) != 0u) {/} else if ((b \& BTN_C) != 0u) {/
 * @mutant s/if ((b \& (BTN_A | BTN_B | BTN_C)) != 0u) leave();/if ((b \& (BTN_A | BTN_B)) != 0u) leave();/
 * @mutant s/(held \& BTN_C) == 0u)/(held \& BTN_C) != 0u)/
 * @mutant s/        sor2_w16(SIXTH, 0u);//
 * @mutant s/sor2_fade_in(COLOURS, 0u, 0x3Fu, 4u);/sor2_fade_in(COLOURS, 0u, 0x3Fu, 3u);/
 * @mutant s/a < 0xFFFFFC2Au/a < 0xFFFFFC26u/
 * @mutant s/sor2_w8(0xFFFFFC17u, 0u);/sor2_w8(0xFFFFFC17u, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_options_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x00F830u, call, "sor2_options_screen", 0u)
