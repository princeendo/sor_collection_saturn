/*
 * The VDP's registers at a screen change (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    REGISTER_TABLE = 0x00162Cu, /* 15 register writes ($8004 ...) */
    PAL_MODE2 = 0x00164Au,      /* $812C: mode register 2 with 30 rows (PAL) */
    REGISTER_COPY = 0xFFFFFDF4u, /* the first five writes, kept in work RAM */
    MODE2_COPY = 0xFFFFFDF6u,
    IO_VERSION = 0xA10001u,     /* bit 6: a PAL console */
};

/*
 * @routine $0015F4
 *
 * Write the 15 VDP register words at $00162C to the control port, keep
 * the first five in $FFFDF4, and on a PAL console (version register
 * $A10001 bit 6, read as a byte) write mode register 2 again as $812C and
 * keep that in $FFFDF6. Its callers read no register it leaves.
 */
void sor2_vdp_init_regs(void) {
    for (uint32_t i = 0; i < 15u; i++) sor2_vdp_ctrl(sor2_be16(sor2_data(REGISTER_TABLE + 2u * i, 2u)));
    const uint8_t *first = sor2_data(REGISTER_TABLE, 10u);
    for (uint32_t i = 0; i < 10u; i++) sor2_w8(REGISTER_COPY + i, first[i]);
    if ((sor2_dev_read(IO_VERSION, 1u) & 0x40u) != 0u) {
        const uint16_t mode2 = sor2_be16(sor2_data(PAL_MODE2, 2u));
        sor2_vdp_ctrl(mode2);
        sor2_w16(MODE2_COPY, mode2);
    }
}
