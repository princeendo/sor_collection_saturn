/*
 * $01BA28 sor2_kind22_hold: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 * The throw ends in sound request $0210, which polls the Z80 bus in the
 * driver; it replays like the rest. A sweep runs the count out with
 * self holding (+$49 bit 5) player 1 ($FFEF00, its bit 4 set), and both
 * +$49 bits 7 set (clear on the route), so it throws, and the throw has
 * mutants.
 *
 * @from 42040
 * @every 1
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --or8 49 A0 --set8 86 FF --set8 87 FF --set8 88 EF --set8 89 00 --or8 FFEF49 90 --max 16
 * @mutant s/set_anim(self, 0x30u);/set_anim(self, 0x32u);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 2u);/sor2_w16(self + OBJ_STATE, 4u);/
 * @mutant s/test_clear8(held + OBJ_FLAGS_49, 0x10u)) {/1) {/
 * @mutant s/SOUND_THROW = 0x0210u/SOUND_THROW = 0x0211u/
 * @mutant /^void sor2_kind22_hold(/,/^}/s/sor2_w16(self + OBJ_STATE, 0x1Eu);/sor2_w16(self + OBJ_STATE, 0x20u);/
 * @mutant /^void sor2_kind22_hold(/,/^}/s/or8(self + OBJ_FLAGS_DE, 0x01u);//
 * @mutant /^void sor2_kind22_hold(/,/^}/s/or8(held + OBJ_FLAGS_48, 0x80u);//
 * @mutant /^void sor2_kind22_hold(/,/^}/s/(void)test_clear8(held + OBJ_FLAGS_49, 0x80u);//
 * @mutant /^void sor2_kind22_hold(/,/^}/s/(void)test_clear8(self + OBJ_FLAGS_49, 0x80u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_hold(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BA28u, call, "sor2_kind22_hold", 2u)
