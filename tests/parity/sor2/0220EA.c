/*
 * $0220EA sor2_ending_next_page: no inputs; its callers read no register
 * it leaves. Work RAM and the port writes, in order, are compared.
 *
 * @from 131650
 * @every 1
 * @sweep FFFC22 0 0 --set8 FF9111 FF
 * @sweep FFFC22 0 0 --set8 FF914E 00 --set8 FF914F 06
 * @mutant s/uint16_t n = 0x13u;/uint16_t n = 0x05u;/
 * @mutant s/sor2_w16(TIME, 0x021Cu);/sor2_w16(TIME, 0x021Du);/
 * @mutant s/sor2_w16(STATE, 3u);/sor2_w16(STATE, 2u);/
 * @mutant s/sor2_w16(HUD_BASE, sor2_be16(sor2_data(rec, 2u)));//
 * @mutant s/sor2_w16(PAGE, (uint16_t)(page + 1u));/sor2_w16(PAGE, page);/
 * @mutant s/if (sor2_r8(LAST_PICTURE) != 0u) return;//
 * @mutant s/sor2_w32(TEXT_LIST, 0x0229E2u);/sor2_w32(TEXT_LIST, 0x0229E4u);/
 * @mutant s/sor2_w32(TEXT_LIST + 8u, 0x022A2Eu);/sor2_w32(TEXT_LIST + 8u, 0x022A06u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_next_page();
    return true;
}

SOR2_PARITY_ENTRY(0x0220EAu, call, "sor2_ending_next_page", 0u)
