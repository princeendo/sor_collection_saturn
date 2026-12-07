/*
 * $0160E4 sor2_electra_shock: Electra in A2 and the pass's D3.B (state
 * $20), from her state table; the pass reads no register it leaves; work
 * RAM is compared. Hits on a player request a $02xx sound, which reads
 * the Z80 bus in the driver; those captures replay and are compared since
 * 2026-12-07, with what follows a hit (the hit object's animation $1A).
 * Sweeps: the count +$D0 over every step (the spark reaching out, coming
 * back, freed), facing either way; frames 0-8; the animation's end.
 *
 * @every 1
 * @nohold-every 1
 * @sweep D0 0 31 --set8 D0 00 --set8 D1 00 --set8 1E 00 --set8 18 00 --set8 19 02
 * @sweep D0 0 30 --step 5 --set8 D0 00 --set8 D1 00 --set8 1E 00 --set8 18 00 --set8 19 02 --or8 0F 01
 * @sweep 18 0 8 --set8 1E 00 --set8 18 00 --set8 19 00
 * @sweep 1E 0 0 --or8 1E 01
 * @mutant s/if ((sor2_r8(self + OBJ_FACING) \& 1u) == 0u) x = 0u - x;/if ((sor2_r8(self + OBJ_FACING) \& 1u) != 0u) x = 0u - x;/
 * @mutant s/(uint16_t)(d0 + 0x49u)/(uint16_t)(d0 + 0x48u)/
 * @mutant s/sor2_w8(slot + OBJ_FRAME_END, 0x1Cu);/sor2_w8(slot + OBJ_FRAME_END, 0x1Du);/
 * @mutant s/(uint16_t)(0x63u - d1)/(uint16_t)(0x64u - d1)/
 * @mutant s/(uint16_t)(d >> 3)/(uint16_t)(d >> 2)/
 * @mutant s/for (unsigned i = 0; i < 8u; i++) {/for (unsigned i = 0; i < 7u; i++) {/
 * @mutant s/\/ 0x240u/\/ 0x200u/
 * @mutant s/if (frame > 7u || frame == 1u) return;/if (frame > 7u) return;/
 * @mutant s/if (count <= 0x0Fu) {/if (count <= 0x0Eu) {/
 * @mutant s/} else if (count <= 0x1Fu) {/} else if (count <= 0x1Eu) {/
 * @mutant s/sor2_w8(last + OBJ_FRAME_END, 0u);/sor2_w8(last + OBJ_FRAME_END, 1u);/
 * @mutant s/sor2_w16(self + OBJ_TICK, 1u);/sor2_w16(self + OBJ_TICK, 2u);/
 * @mutant s/set_anim(sor2_r32(self + OBJ_HIT), 0x1Au);/set_anim(sor2_r32(self + OBJ_HIT), 0x18u);/
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_49) \& 0x02u) != 0u) set_anim/if ((sor2_r8(self + OBJ_FLAGS_49) \& 0x04u) != 0u) set_anim/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_shock(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0160E4u, call, "sor2_electra_shock", 2u)
