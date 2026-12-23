/*
 * $01061C sor1_z80_load: no argument. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 00
 * @mutant / sor1_z80_load(/,/^}/s/0xFF7000u + i), 1u/0xFF7000u + i) ^ (i == 4000u), 1u/
 * @mutant / sor1_z80_load(/,/^}/s/0xFF7000u + i), 1u/0xFF7000u + i) ^ (i == 7878u), 1u/
 * @mutant / sor1_z80_load(/,/^}/s/Z80_RAM + i,/Z80_RAM + i + (i == 4000u),/
 * @mutant / sor1_z80_load(/,/^}/s/Z80_RAM + i,/Z80_RAM + 1u + i,/
 * @mutant / sor1_z80_load(/,/^}/s/7879u/7878u/
 * @mutant / sor1_z80_load(/,/^}/s/7879u/7880u/
 * @mutant / sor1_z80_load(/,/^}/s/7879u; i++/7879u; i += 2u/
 * @mutant / sor1_z80_load(/,/^}/s/0x1FF8u/0x1FF9u/
 * @mutant / sor1_z80_load(/,/^}/s/i < 4u/i < 3u/
 * @mutant / sor1_z80_load(/,/^}/s/0x07u, 0x80u/0x07u, 0x00u/
 * @mutant / sor1_z80_load(/,/^}/s/0x00u, 0x80u/0x00u, 0x00u/
 * @mutant / sor1_z80_load(/,/^}/s/0x07u/0x06u/
 * @mutant / sor1_z80_load(/,/^}/s/{ 0x00u/{ 0x01u/
 * @mutant / sor1_z80_load(/,/^}/s/^    sor1_dev_write(Z80_RESET, 0x0000u, 2u);/    ;/
 * @mutant / sor1_z80_load(/,/^}/s/^    sor1_dev_write(Z80_BUS, 0x0000u, 2u);/    ;/
 * @mutant / sor1_z80_load(/,/^}/s/^    sor1_dev_write(Z80_BUS, 0x0100u, 2u);/    ;/
 * @mutant / sor1_z80_load(/,/^}/s/^    sor1_dev_write(Z80_RESET, 0x0100u, 2u);/    ;/
 * @mutant / sor1_z80_load(/,/^}/s/0x0100u, 2u/0x0001u, 2u/
 * @mutant / sor1_z80_load(/,/^}/s/0x0100u, 2u/0x0001u, 1u/
 * @mutant / sor1_z80_load(/,/^}/s/(Z80_BUS, 1u)/(Z80_BUS, 2u)/
 * @mutant / sor1_z80_load(/,/^}/s/\& 1u) != 0u/\& 1u) == 0u/
 * @mutant / sor1_z80_load(/,/^}/s/\& 1u) != 0u/\& 0x80u) != 0u/
 * @mutant / sor1_z80_load(/,/^}/s/^    while (.*$/    ;/
 * @mutant / sor1_z80_load(/,/^}/s/0xFF7000u);/0xFF7002u);/
 * @mutant / sor1_z80_load(/,/^}/s/^    sor1_kosinski(0x0795A2u, 0xFF7000u);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_z80_load();
    return true;
}

SOR1_PARITY_ENTRY(0x01061Cu, call, "sor1_z80_load", 0u)
