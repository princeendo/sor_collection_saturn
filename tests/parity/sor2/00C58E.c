/*
 * $00C58E sor2_knee_state: the player in A2, the dispatcher's D3.B (for
 * $004CBE's $0048E6). Its callers (the dispatchers $00B44E and $00B4CC)
 * read no register or flag it leaves; work RAM and the sound driver's
 * port writes are compared, through $004CBE's sound requests that read
 * the Z80 or YM bus too (2026-12-07); nothing follows them here.
 *
 * The sweeps force: the last frame (+$1E bit 0) with the knee count +$72
 * 0-6 and both facings; the held enemy (at $FFF100) in states 4-8; a hit
 * (+$49 bit 2, the hitter at $FFF100) with and without the last frame.
 *
 * @every 3
 * @sweep 72 0 6 --step 2 --or8 1E 01 --set8 72 00 --set8 73 00
 * @sweep 0E 0 1 --or8 1E 01 --set8 0E 00 --set8 0F 00 --set8 72 00 --set8 73 00
 * @sweep FFF100 4 8 --step 2 --or8 1E 01 --set8 72 00 --set8 73 00 --set8 86 FF --set8 87 FF --set8 88 F1 --set8 89 00 --set8 FFF100 00 --set8 FFF101 00
 * @sweep 1D 0 1 --set8 1E 00 --or8 49 04 --set8 8A FF --set8 8B FF --set8 8C F1 --set8 8D 00 --set8 8E 00 --set8 8F 10
 * @mutant s/    if (sor2_hit_reaction(self)) return;/    (void)sor2_hit_reaction(self);/
 * @mutant s/sor2_hit_test(self, d3);//
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u/OBJ_FLAGS_1E) \& 0x02u/
 * @mutant s/OBJ_STATE) != 6u)/OBJ_STATE) != 4u)/
 * @mutant s/OBJ_72) + 2u)/OBJ_72) + 1u)/
 * @mutant s/if (n != 6u) {/if (n != 4u) {/
 * @mutant s/set_anim(self, 8u);/set_anim(self, 0x0Au);/
 * @mutant s/OBJ_STATE, 0x1Au)/OBJ_STATE, 0x1Bu)/
 * @mutant s/clear8(self + OBJ_FLAGS_49, 0x20u);/clear8(self + OBJ_FLAGS_49, 0x10u);/
 * @mutant s/sor2_w16(self + OBJ_72, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);//
 * @mutant s/(uint16_t)(facing(obj) | bits)/(uint16_t)(bits)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_knee_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00C58Eu, call, "sor2_knee_state", 2u)
