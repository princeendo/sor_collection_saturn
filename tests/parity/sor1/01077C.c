/*
 * $01077C sor1_opening: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFDA66 01 --set8 FFDA67 7B
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFDA66 01 --set8 FFDA67 7C
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 02 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFDA66 01 --set8 FFDA67 90
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB4A 00 --set8 FFFB4B 01
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB4A 00 --set8 FFFB4B 02
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 06 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFDA66 01 --set8 FFDA67 FA
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 06 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFDA66 01 --set8 FFDA67 F9
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB4A 00 --set8 FFFB4B 01
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 08 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB4A 00 --set8 FFFB4B 00
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 0A --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00
 * @sweep FFFF00 0 0 --set8 FFFB48 00 --set8 FFFB49 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFF420 00 --set8 FFF421 00 --set8 FFF4A0 0E --set8 FFF4A1 EE
 * @mutant s/fade_in(16u)/fade_in(15u)/
 * @mutant s/fade_in(16u) != 0u/fade_in(16u) == 0u/
 * @mutant s/slide(4u) >= 0x178u/slide(4u) > 0x178u/
 * @mutant s/slide(4u)/slide(5u)/
 * @mutant s/0x60u/0x61u/
 * @mutant s/        sor1_stage_music();/        ;/
 * @mutant s/slide(0xFFFAu) < 0x200u/slide(0xFFFAu) <= 0x200u/
 * @mutant s/0xFFFB4Au, 0x30u/0xFFFB4Au, 0x31u/
 * @mutant s/0xFFFB4Au) - 1u/0xFFFB4Au) - 2u/
 * @mutant s/0x40u);/0x41u);/
 * @mutant s/0xFFFF00u, 0x14u/0xFFFF00u, 0x16u/
 * @mutant s/step + 2u/step + 4u/
 * @mutant s/0xFFDA38u) + step/0xFFDA38u) - step/
 * @mutant s/at < 0xFFDA3Eu/at < 0xFFDA36u/
 * @mutant s/at < 0xFFDA6Eu/at < 0xFFDA66u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_opening();
    return true;
}

SOR1_PARITY_ENTRY(0x01077Cu, call, "sor1_opening", 0u)
