/*
 * $0014F2 sor1_options_move: no argument; Z clear when the line moved.
 *
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 18 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1C --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 20 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 24 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 18 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1C --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 20 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 24 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 18 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1C --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 20 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 24 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 10 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 12 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 16 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 18 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1A --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1C --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 1E --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 20 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 22 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 24 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 26 --set8 FFFA7B 01 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 03 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 00 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 FC --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A B9 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 12 --set8 FFF00B 00 --set8 FFF00C B9
 * @sweep FFFF00 0 0 --set8 FFFC05 01 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 12 --set8 FFF00B 13 --set8 FFF00C 14
 * @sweep FFFF00 0 0 --set8 FFFC05 02 --set8 FFFB0E 00 --set8 FFFB0F 14 --set8 FFFA7B 00 --set8 FFF00A 12 --set8 FFF00B 00 --set8 FFF00C 00
 * @mutant s/0xFFFC05u) \& 3u/0xFFFC05u) \& 7u/
 * @mutant s/(pressed \& 1u) == 0u/(pressed \& 2u) != 0u/
 * @mutant s/(line \& 0xFFu) == 0x1Cu/(line \& 0xFFu) == 0x1Eu/
 * @mutant s/>= 0x26u) line = 0x10u/>= 0x28u) line = 0x10u/
 * @mutant s/line - 6u/line - 2u/
 * @mutant s/(line \& 0xFFu) == 0x20u/(line \& 0xFFu) == 0x1Eu/
 * @mutant s/< 0x10u) line = 0x24u/<= 0x10u) line = 0x24u/
 * @mutant s/bool all = sor1_r8(0xFFFA7Bu) != 0u/bool all = false/
 * @mutant s/return !waiting;/return true;/
 * @mutant s/queue(0xB9u)/queue(0xB8u)/
 * @mutant s/line = 0x18u/line = 0x1Au/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor1_options_move() == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x0014F2u, call, "sor1_options_move", 0u)
