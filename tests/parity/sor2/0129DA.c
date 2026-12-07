/*
 * $0129DA sor2_kind38_start_state: the enemy in A2. The pass reads no
 * register it leaves; work RAM (the palette buffer too) is compared. The
 * sweeps take each way in (+$CF 1, 2, 3, and +$CE's high byte set with
 * +$CF 0), +$C1 set, and the levels 0 to 9 (7 at most is used).
 *
 * @from 60100
 * @every 1
 * @sweep FFFC22 0 0 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CF 02
 * @sweep FFFC22 0 0 --set8 CF 03
 * @sweep FFFC22 0 0 --set8 CE 01 --set8 CF 00
 * @sweep FFFC22 0 0 --set8 C1 03
 * @sweep FFFC22 0 0 --set8 CF 01 --set8 C1 03
 * @sweep DE 0 9 --set8 DF 00 --max 32
 * @mutant s/if (level > 7u) level = 7u;/if (level > 6u) level = 6u;/
 * @mutant s/TRAITS = 0x012A40u/TRAITS = 0x012A20u/
 * @mutant s/PALETTE_A = 0x012BA8u/PALETTE_A = 0x012BCAu/
 * @mutant s/how = sor2_r8(self + OBJ_HOW + 1u)/how = sor2_r8(self + OBJ_HOW)/
 * @mutant s/case 1u:/case 3u:/
 * @mutant s/HIGH = 0xFF000000u/HIGH = 0xFE000000u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x34u);/sor2_w16(self + OBJ_STATE, 0x32u);/
 * @mutant s/set_anim(self, 0x06u);/set_anim(self, 0x04u);/
 * @mutant s/or8(self + OBJ_FLAGS_DE, 0x08u);//
 * @mutant s/clr8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/sor2_w8(self + OBJ_CHAIN, 0u);//
 * @mutant s/sor2_w32(self + OBJ_SPEED_Z, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0129DAu, call, "sor2_kind38_start_state", 2u)
