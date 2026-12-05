/*
 * $00DD76 sor2_enemy_pass_start: the caller's D3.B. Its callers read no
 * register it leaves. The pass itself ($00DD9E) is checked through
 * $00DD8A's spec. The route calls it 26 times, 3 of them in Stage 1; a
 * call at frame 60151 runs a handler outside the slice ($0129DA, kind
 * $26), which every fifth call leaves out. In these captures the new
 * section's header ($00DE6A) waits for a frame, so replays stop there,
 * before $FFFCD0 = $32 and the pass (past the wait, the captures run
 * later stages' handlers outside the slice, $01851E and $01C2EA, or
 * sounds that take the Z80 bus).
 *
 * @every 5
 * @mutant s/sor2_w16(ENEMY_LIMIT, 0xFFFFu);/sor2_w16(ENEMY_LIMIT, 0xFFFEu);/
 * @mutant s/sor2_w16(ENEMY_LIMIT, 0xFFFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_pass_start((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00DD76u, call, "sor2_enemy_pass_start", 2u)
