/*
 * $01851E sor2_kind1a_setup_state: kind $1A in A2, D3.B, from its state
 * table; work RAM is compared, and D3.B when +$DE bit 4 is set (the pass
 * then hands it to the next handler; the walk's D3 is not modelled). The
 * sweeps force each start (+$CE's low byte 0-3, and 4) and levels past
 * 10. Start 3's state $26 is overwritten by the lunge's $1E, so it has
 * no mutant of its own; its D3.B (the lunge's start, $00F234's) is not
 * checked either, as that start leaves +$DE bit 4 clear.
 *
 * @from 21000
 * @every 1
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00 --max 16
 * @sweep FFFC22 0 0 --set8 DF 0C --max 8
 * @mutant s/if (level > 10u) level = 10u;/if (level > 9u) level = 9u;/
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level * 16u/
 * @mutant s/set_state(self, 0x0022u, 0x0008u);/set_state(self, 0x0022u, 0x000Au);/
 * @mutant s/drop_in(self, 0x0024u);/drop_in(self, 0x0026u);/
 * @mutant s/HIGH_UP = 0xFF000000u/HIGH_UP = 0xFF800000u/
 * @mutant s/const uint8_t start = sor2_r8(self + OBJ_START + 1u);/const uint8_t start = sor2_r8(self + OBJ_START);/
 * @mutant s/return lunge_start(self);/return sor2_kind1a_lunge_check(self);/
 * @mutant s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 * @mutant s/return sor2_kind1a_lunge_check(self);/(void)sor2_kind1a_lunge_check(self); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d3 = sor2_kind1a_setup_state(in->a[2], (uint8_t)in->d[3]);
    /* Bit 4 of +$DE clear: the area move replaces D3.B (work RAM is compared). */
    return (sor2_r8(in->a[2] + 0xDEu) & 0x10u) == 0u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01851Eu, call, "sor2_kind1a_setup_state", 2u)
