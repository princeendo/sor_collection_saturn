/*
 * $00AF6E sor2_hop_attack_state: the player in A2, the dispatcher's D3.B
 * (for $004CBE's $0048E6). Its callers ($00B47A, $00B516) read no
 * register it leaves; work RAM and the port writes are compared.
 *
 * @route 1p-grapple
 * @every 1
 * @from 2300
 * @unreplayable
 * @sweep 18 -2 2 --set8 4A 00 --max 32
 * @sweep FFFC22 0 0 --set8 4A 00 --or8 1E 01 --set8 9E 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 02 --max 16
 * @sweep 5E -8 8 --set8 4A 00 --set8 18 00 --set8 19 02 --set8 48 00 --max 32
 * @sweep 2E -3 3 --set8 4A 00 --set8 18 00 --set8 19 02 --set8 48 00 --max 32
 * @sweep 18 -1 1 --set8 4A 00 --or8 48 04 --max 32
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 * @mutant s/OBJ_FRAME_END) \& 1u) != 0u/OBJ_FRAME_END) \& 2u) != 0u/
 * @mutant s/OBJ_COMBO) - 8u/OBJ_COMBO) - 7u/
 * @mutant s/if ((sor2_r8(self + OBJ_FLAGS_48) \& 0x04u) != 0u) return;//
 * @mutant s/OBJ_FRAME) > 4) return;/OBJ_FRAME) > 5) return;/
 * @mutant s/vz + 0x4000u/vz + 0x2000u/
 * @mutant s/if ((next \& 0x80000000u) != 0u || /if (/
 * @mutant s/sor2_hit_test(self, d3);//
 * @mutant s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_hop_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00AF6Eu, call, "sor2_hop_attack_state", 2u)
