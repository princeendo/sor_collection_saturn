/*
 * $008790 sor2_walk_in_start: the caller's D3.B. Its callers read no
 * register it leaves; work RAM and the port writes are compared. Every
 * call is captured (Stage 1's and stage 2's; $0087A8's spec checks the
 * frame). The sweep sets the bytes it clears and the words it sets.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFC60 01 --set8 FFFC63 01 --set8 FFEF58 05 --set8 FFF058 05 --set8 FFEFAF 03 --set8 FFF0AF 03
 * @mutant s/sor2_w32(0xFFFFFC60u, 0u);/sor2_w16(0xFFFFFC60u, 0u);/
 * @mutant s/sor2_w16(PLAYER1 + 0xAEu, 0x10u);/sor2_w16(PLAYER1 + 0xAEu, 0x11u);/
 * @mutant s/sor2_w8(PLAYER1 + 0x58u, 0u);//
 * @mutant s/sor2_w16(PLAYER2 + 0xAEu, 0x10u);//
 * @mutant s/sor2_w8(PLAYER2 + 0x58u, 0u);/sor2_w8(PLAYER2 + 0x59u, 0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_walk_in_start((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x008790u, call, "sor2_walk_in_start", 2u)
