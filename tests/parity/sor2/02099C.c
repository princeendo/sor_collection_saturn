/*
 * $02099C sor2_kind58_fly_attack_state: the enemy in A2 and the
 * dispatcher's D3.B, from the enemy dispatcher ($00DDE6, table $0207F2
 * state 2), which reads no register it leaves. It holds $020B4C (the hit
 * check, which returns past it). Sound requests $0451 and $0452 are
 * compared through work RAM and port writes.
 *
 * @from 40100
 * @every 1
 * @sweep FFFC22 0 0 --or8 49 04 --or8 48 FE
 * @sweep FFFC22 0 0 --set8 C0 00 --set8 C1 00
 * @mutant s/if ((flags \& 0x04u) == 0u) return false;/if ((flags \& 0x08u) == 0u) return false;/
 * @mutant s/\& ~0x64u) | 0x80u)/\& ~0x60u) | 0x80u)/
 * @mutant s/OBJ_FLAGS_48) \& 0x01u)/OBJ_FLAGS_48) \& 0x03u)/
 * @mutant s/STATE_HIT = 0x04u/STATE_HIT = 0x06u/
 * @mutant s/    sor2_w16(self + OBJ_LINK, 0xFFFFu);//
 * @mutant s/SOUND_HIT = 0x0452u/SOUND_HIT = 0x0451u/
 * @mutant s/    sor2_enemy_hit_test(self, d3);//
 * @mutant s/SOUND_WAIT_BASE = 0xA0u/SOUND_WAIT_BASE = 0xA1u/
 * @mutant s/SOUND_FLY = 0x0451u/SOUND_FLY = 0x0450u/
 * @mutant s/ANIM_FLY = 0x30u/ANIM_FLY = 0x32u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_fly_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x02099Cu, call, "sor2_kind58_fly_attack_state", 2u)
