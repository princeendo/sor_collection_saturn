/*
 * $014E16 sor2_barbon_start: the enemy in A2, from the enemy dispatcher
 * ($00DDE6, table $014DB2 state $14), which reads no register it leaves.
 *
 * +$CE = 1 waits at the bar ($015458), whose break-out sound $0211
 * reads the Z80 bus in the driver; those captures replay and are
 * compared since 2026-12-07.
 *
 * @every 1
 * @sweep CE 0 5 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 00 --set8 CF 05
 * @sweep DF 0 0 --set8 DF 05
 * @sweep DF 0 0 --set8 DF 06
 * @mutant s/0x014E82u, 5u/0x014E84u, 5u/
 * @mutant s/0x014E82u, 5u/0x014E82u, 4u/
 * @mutant s/enter(self, 0x22u, 0x20u);/enter(self, 0x22u, 0x22u);/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x04u);//
 * @mutant s/enter(self, 0x2Eu, 0x00u);/enter(self, 0x2Eu, 0x02u);/
 * @mutant s/sor2_load_palette(0x015014u);/sor2_load_palette(0x015016u);/
 * @mutant s/enter(self, 0x2Cu, 0x1Au);/enter(self, 0x2Cu, 0x18u);/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x08u);/set8(self + OBJ_FLAGS_DE, 0x10u);/
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x80u);/clr8(self + OBJ_FLAGS_49, 0x40u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_start(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014E16u, call, "sor2_barbon_start", 2u)
