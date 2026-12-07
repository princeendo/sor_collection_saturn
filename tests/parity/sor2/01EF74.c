/*
 * $01EF74 sor2_kind48_throw_high: kind $30 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. Sounds
 * that read the Z80 bus replay and are compared since 2026-12-07; the
 * steps after the throw's sound have mutants. The throw's animation's bit 0 is
 * the thrower's facing ($01F160), so its mutant changes bit 1.
 *
 * @from 126000
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 00 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --set8 CE 00 --set8 CF 01 --max 16
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 08 --max 16
 * @sweep FFFC22 0 0 --or8 49 04 --max 8
 * @mutant s/0xFFC80000u, 0xFFC00000u, 0x003Cu/0xFFC80000u, 0xFFC00000u, 0x003Eu/
 * @mutant s/0xFFFFC000u, 0xFFFFu/0xFFFFC000u, 0x0001u/
 * @mutant s/if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;/if (sor2_hold_reaction(self)) return;/
 * @mutant s/sor2_w16(self + OBJ_COUNT, 0x0020u);/sor2_w16(self + OBJ_COUNT, 0x0021u);/
 * @mutant s/set_state(self, 0x0002u, 0x0000u);/set_state(self, 0x0004u, 0x0000u);/
 * @mutant s/sor2_w16(self + OBJ_THROWS, 0u);/sor2_w16(self + OBJ_THROWS, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_throw_high(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EF74u, call, "sor2_kind48_throw_high", 2u)
