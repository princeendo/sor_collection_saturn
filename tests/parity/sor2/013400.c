/*
 * $013400 sor2_kind38_attack: the object in A2 and the dispatcher's D3.B
 * (for $00F03A). Its dispatcher reads no register it leaves; work RAM is
 * compared.
 *
 * @from 60800
 * @every 1
 * @sweep FFFC22 0 0 --set8 DF 0A --set8 CE 01
 * @sweep FFFC22 0 0 --set8 DF 03 --set8 CE 01
 * @mutant s/if (level > 7u) level = 7u;/if (level > 6u) level = 6u;/
 * @mutant s/0x12u - 2u/0x14u - 2u/
 * @mutant s/sor2_w8(self + OBJ_CE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x013400u, call, "sor2_kind38_attack", 2u)
