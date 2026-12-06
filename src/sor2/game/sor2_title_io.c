/*
 * The I/O ports' set-up at boot (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    IO_CTRL1 = 0xA10009u, /* the control ports of pads 1, 2 and the expansion port */
    IO_CTRL2 = 0xA1000Bu,
    IO_CTRL3 = 0xA1000Du,
    IO_TH_OUT = 0x40u, /* TH an output, the other lines inputs */
};

/*
 * @routine $001998
 *
 * Set the three I/O control ports ($A10009, $A1000B, $A1000D) to $40,
 * byte writes in that order. Its caller (the reset code at $00045C)
 * reads no register it leaves.
 */
void sor2_init_io_ports(void) {
    sor2_dev_write(IO_CTRL1, IO_TH_OUT, 1u);
    sor2_dev_write(IO_CTRL2, IO_TH_OUT, 1u);
    sor2_dev_write(IO_CTRL3, IO_TH_OUT, 1u);
}
