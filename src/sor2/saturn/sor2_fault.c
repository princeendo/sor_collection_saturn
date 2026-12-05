/*
 * The Saturn's answer to a read no pack holds (sor2_data.c) or a device
 * access the I/O shim does not answer (sor2_sat_io.c): stop with the address
 * on the halt screen (master plan §1.2 rule 2: a trap is a failure report,
 * never a fallback). Saturn only; the host tests define their own.
 */
#include <stdint.h>

#include "sor2_sat.h"

const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    addr &= 0xFFFFFFu;
    const bool device = addr >= 0xA00000u && addr < 0xE00000u;
    sor2_sat_stop(device ? SOR2_SAT_DEVICE : SOR2_SAT_NO_PACK, addr, len);
}
