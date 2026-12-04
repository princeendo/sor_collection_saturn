/*
 * $00AE96 sor2_attack_state: the object in A2, the dispatcher's D3.B
 * (for $004CBE's $0048E6). Its callers (the state dispatch at $00B47A,
 * $00B516) read no register it leaves; work RAM is compared.
 *
 * @every 20
 * @unreplayable
 * @sweep 18 -2 2 --set8 4A 00
 * @sweep 2 -64 64 --step 4 --set8 4A 00 --poke 6A 200
 * @sweep 18 -1 1 --set8 4A 00 --or8 1E 01 --set8 A6 FF
 * @sweep 18 -1 1 --set8 4A 00 --or8 1E 01 --set8 A6 00 --set8 5F 01
 * @sweep 18 -1 1 --set8 4A 01
 * @mutant s/if (n == 0u) return false;/if (n == 1u) return false;/
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u/OBJ_FLAGS_1E) \& 0x02u/
 * @mutant s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 * @mutant s/if (sor2_r8(self + OBJ_HIT_LANDED) == 0u) return;//
 * @mutant s/OBJ_COMBO) - 8u/OBJ_COMBO) - 4u/
 * @mutant s/sor2_w8(self + OBJ_HIT_LANDED, 0xFFu)/sor2_w8(self + OBJ_HIT_LANDED, 0x7Fu)/
 * @mutant s/0x02u) != 0u) sor2_w8(self + OBJ_HIT_LANDED/0x02u) == 0u) sor2_w8(self + OBJ_HIT_LANDED/
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);//
 * @mutant s/sor2_hit_test(self, d3);//
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/sor2_r16(self + OBJ_ANIM) \& 1u)/sor2_r16(self + OBJ_ANIM) \& 3u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00AE96u, call, "sor2_attack_state", 2u)
