/*
 * $008EAC sor1_first_screen_start: no argument. No result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF44 00 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFD7F 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFFB00 12 --set8 FFFB01 34 --set8 FFFB02 12 --set8 FFFB03 34 --set8 FFFB04 12 --set8 FFFB05 34 --set8 FFFB0A 12 --set8 FFFB0B 34 --set8 FFFB0C 12 --set8 FFFB0D 34
 * @sweep FFFF00 0 0 --set8 FFFF44 80 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFD7F 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFFB00 12 --set8 FFFB01 34 --set8 FFFB02 12 --set8 FFFB03 34 --set8 FFFB04 12 --set8 FFFB05 34 --set8 FFFB0A 12 --set8 FFFB0B 34 --set8 FFFB0C 12 --set8 FFFB0D 34
 * @sweep FFFF00 0 0 --set8 FFFF44 7F --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34 --set8 FFFD7F 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFFB00 12 --set8 FFFB01 34 --set8 FFFB02 12 --set8 FFFB03 34 --set8 FFFB04 12 --set8 FFFB05 34 --set8 FFFB0A 12 --set8 FFFB0B 34 --set8 FFFB0C 12 --set8 FFFB0D 34
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFF48u/0xFFFF46u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFF46u/0xFFFF48u/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_vdp_clear();/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_z80_load();/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_pads_ignore();/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFF00u) + 2u/0xFFFF00u) + 4u/
 * @mutant / sor1_first_screen_start(/,/^}/s/507u/506u/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_palette_load(0x07228Au);/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_tiles_unpack(0x0301u);/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_enigma_maps(1u);/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/^    sor1_tilemaps(1u);/    ;/
 * @mutant / sor1_first_screen_start(/,/^}/s/tilemaps(1u)/tilemaps(2u)/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x80u) != 0u/0x80u) == 0u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x80u) != 0u/0x40u) != 0u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x45B4/0x45B6/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x27D427CDu/0x27D427CCu/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x0EEEu/0x0EE0u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFF422u/0xFFF424u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x0028u/0x0029u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0x0040u/0x0041u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFB00u, 0u/0xFFFB00u, 1u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFB0Au, 0u/0xFFFB0Au, 1u/
 * @mutant / sor1_first_screen_start(/,/^}/s/0xFFFF06u, 0u/0xFFFF06u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_first_screen_start();
    return true;
}

SOR1_PARITY_ENTRY(0x008EACu, call, "sor1_first_screen_start", 0u)
