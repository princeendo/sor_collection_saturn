/* Batch 82: the Z80's program. */
#include "sor1_game.h"

enum { Z80_RAM = 0xA00000, Z80_BUS = 0xA11100, Z80_RESET = 0xA11200 };

/* @routine $01061C
 * Load the Z80's program: take its bus, unpack the 7,879 bytes at $FF7000 and copy them, set the four
 * bytes at $1FF8, reset it and give the bus back. The original's ROR.B #8,D0 between the two
 * reset writes is a delay: it leaves D0 as it was. */
void sor1_z80_load(void) {
    static const uint8_t tail[4] = { 0x00u, 0x80u, 0x07u, 0x80u };
    sor1_dev_write(Z80_RESET, 0x0100u, 2u);
    sor1_dev_write(Z80_BUS, 0x0100u, 2u);
    while ((sor1_dev_read(Z80_BUS, 1u) & 1u) != 0u) {}
    sor1_kosinski(0x0795A2u, 0xFF7000u);
    for (uint32_t i = 0u; i < 7879u; i++) sor1_dev_write(Z80_RAM + i, sor1_r8(0xFF7000u + i), 1u);
    for (uint32_t i = 0u; i < 4u; i++) sor1_dev_write(Z80_RAM + 0x1FF8u + i, tail[i], 1u);
    sor1_dev_write(Z80_RESET, 0x0000u, 2u);
    sor1_dev_write(Z80_RESET, 0x0100u, 2u);
    sor1_dev_write(Z80_BUS, 0x0000u, 2u);
}
