/*
 * $001998 sor2_init_io_ports: no inputs; its caller (the reset code)
 * reads no register it leaves. The port writes are compared. It runs
 * once, at boot.
 *
 * @from 0
 * @every 1
 * @mutant s/IO_CTRL2 = 0xA1000Bu/IO_CTRL2 = 0xA1000Au/
 * @mutant s/IO_TH_OUT = 0x40u/IO_TH_OUT = 0x00u/
 * @mutant s/sor2_dev_write(IO_CTRL3, IO_TH_OUT, 1u)/sor2_dev_write(IO_CTRL3, IO_TH_OUT, 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_init_io_ports();
    return true;
}

SOR2_PARITY_ENTRY(0x001998u, call, "sor2_init_io_ports", 0u)
