/*
 * $00DD12 sor2_reset_enemies: no register inputs; its callers read no
 * register it leaves. Work RAM is compared.
 *
 * @every 1
 * @mutant s/sor2_w16(obj + OBJ_KIND, 8u);/sor2_w16(obj + OBJ_KIND, 6u);/
 * @mutant s/i < ENEMY_COUNT; i++) {$/i < 5u; i++) {/
 * @mutant s/sor2_w16(FCDA, 0x7F28u);/sor2_w16(FCDA, 0x7F29u);/
 * @mutant s/sor2_w16(LAST_SECTION, 0xFFFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_reset_enemies();
    return true;
}

SOR2_PARITY_ENTRY(0x00DD12u, call, "sor2_reset_enemies", 2u)
