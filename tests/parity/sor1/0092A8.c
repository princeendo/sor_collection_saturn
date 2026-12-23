/*
 * $0092A8 sor1_select_mode: no argument. No result.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 02 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 02 --set8 FFFB0C 00 --set8 FFFB0D 01 --set8 FFFF18 03
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 02 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFFF18 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 02 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFFF18 03
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 01 --set8 FFF908 00 --set8 FFF909 00
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 01 --set8 FFF908 00 --set8 FFF909 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 01 --set8 FFF908 00 --set8 FFF909 02
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 02 --set8 FFF908 00 --set8 FFF909 00
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 02 --set8 FFF908 00 --set8 FFF909 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 02 --set8 FFF908 00 --set8 FFF909 02
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 03 --set8 FFF908 00 --set8 FFF909 00
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 03 --set8 FFF908 00 --set8 FFF909 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 04 --set8 FFFF18 03 --set8 FFF908 00 --set8 FFF909 02
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 06 --set8 FFF90A 00 --set8 FFF90B 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 06 --set8 FFF90A 00 --set8 FFF90B 02
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 08 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 08 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFF904 00 --set8 FFF905 0A --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFFCA 00 --set8 FFFFCB 02 --set8 FFFF20 55 --set8 FFFF21 55 --set8 FFFF22 55 --set8 FFFF23 55 --set8 FFFF24 55 --set8 FFFF25 55
 * @mutant / sor1_select_mode(/,/^}/s/0x8Au/0x8Bu/
 * @mutant / sor1_select_mode(/,/^}/s/sor1_fade_in_all() != 0u/sor1_fade_in_all() == 0u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFB95Cu, 1u/0xFFB95Cu, 2u/
 * @mutant / sor1_select_mode(/,/^}/s/== 3u/== 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFBA5Cu, 1u/0xFFBA5Cu, 2u/
 * @mutant / sor1_select_mode(/,/^}/s/^        sor1_select_blink();/        ;/
 * @mutant / sor1_select_mode(/,/^}/s/^        sor1_objects_frame();/        ;/
 * @mutant / sor1_select_mode(/,/^}/s/== 1u ? 1u : 2u/== 1u ? 2u : 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0x0040u/0x0041u/
 * @mutant / sor1_select_mode(/,/^}/s/0x0012u/0x0013u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFF90Au) - 1u/0xFFF90Au) - 2u/
 * @mutant / sor1_select_mode(/,/^}/s/sor1_fade_out() == 0u/sor1_fade_out() != 0u/
 * @mutant / sor1_select_mode(/,/^}/s/2u + 1u)/2u + 2u)/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF1Au, 3u/0xFFFF1Au, 2u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF1Cu, 3u/0xFFFF1Cu, 2u/
 * @mutant / sor1_select_mode(/,/^}/s/0x0028u/0x002Au/
 * @mutant / sor1_select_mode(/,/^}/s/0xE1u/0xE2u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF21u, 0u/0xFFFF21u, 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF22u, 0u/0xFFFF22u, 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF24u, 0u/0xFFFF24u, 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF25u, 0u/0xFFFF25u, 1u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF20u, lives/0xFFFF20u, 0u/
 * @mutant / sor1_select_mode(/,/^}/s/0xFFFF23u, lives/0xFFFF23u, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_select_mode();
    return true;
}

SOR1_PARITY_ENTRY(0x0092A8u, call, "sor1_select_mode", 0u)
