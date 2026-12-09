/*
 * $01AA0E sor2_kind16_setup_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01A976 state $14); work RAM is compared,
 * and D3.B when +$DE bit 4 is set (the dispatcher then hands it to the
 * next handler; the fight's D3 is not modelled). Sweeps take each starting move (+$CE
 * low four bits 0 to 4 and 8 to $0B, with high bits for move 2), the
 * three kinds and a level above $0A.
 *
 * @from 33480
 * @every 1
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 30 --set8 C 00 --set8 D 34
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 50 --set8 C 00 --set8 D 36 --set8 DF 0C
 * @sweep CE 0 4 --set8 CE 01 --set8 CF F0 --set8 DF 03
 * @sweep CE 8 11 --set8 CE 00 --set8 CF 00
 * @mutant s/if (level > 0x0Au) level = 0x0Au;/if (level > 0x0Bu) level = 0x0Bu;/
 * @mutant s/take_own_item(self, 0x44u, 0x0220u, 0x10u);/take_own_item(self, 0x44u, 0x0220u, 0x18u);/
 * @mutant s/take_own_item(self, 0x42u, 0x022Eu, 0x20u);/take_own_item(self, 0x42u, 0x022Eu, 0x28u);/
 * @mutant s/<< 16) >> 1)/<< 16) >> 2)/
 * @mutant s/sor2_w32(self + OBJ_Z, 0xFF000000u);/sor2_w32(self + OBJ_Z, 0xFE000000u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x46u);/sor2_w16(self + OBJ_STATE, 0x47u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x48u);/sor2_w16(self + OBJ_STATE, 0x4Au);/
 * @mutant s/set8(self + OBJ_FLAGS_0A, 0x80u);/set8(self + OBJ_FLAGS_0A, 0x40u);/
 * @mutant s/sor2_w16(self + OBJ_KIND, KIND_PLAIN);/sor2_w16(self + OBJ_KIND, 0x17u);/
 * @mutant s/switch (move \& 0x0Fu) {/switch (move \& 0x07u) {/
 * @mutant s/return sor2_kind16_lurk_state(self, d3);/(void)sor2_kind16_lurk_state(self, d3); return d3;/
 * @mutant s/return sor2_enemy_wait_wake_d3(self, d3);/(void)sor2_enemy_wait_wake_d3(self, d3); return d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d3 = sor2_kind16_setup_state(in->a[2], (uint8_t)in->d[3]);
    /* Bit 4 of +$DE clear: the area move replaces D3.B (work RAM is compared). */
    return (sor2_r8(in->a[2] + 0xDEu) & 0x10u) == 0u || d3 == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x01AA0Eu, call, "sor2_kind16_setup_state", 2u)
