/*
 * $00B558 sor2_player_wait_start: the player in A2, the other player in
 * A1 (for $00B776), the buttons in D7.W. Its callers (the dispatchers
 * $00B44E and $00B4CC) read no register it leaves; work RAM and the VDP
 * port writes are compared.
 *
 * It also checks $00B776 (the join), which has no spec of its own (see
 * src/sor2/game/sor2_player_states.c). The route never calls this entry
 * (both players play); the join script gives two captures. The sweeps
 * force: $FFFC6D set; the blink count +$3A over its bits 4-5; start (D7
 * bit 7) with the other player ($FFEF00) in states $30-$38 and both of
 * the same kind, kinds 2 and 6 (the wrap to 0), and of different kinds.
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFC6D 01
 * @sweep 3A 0 64 --step 4 --set8 3A 00 --set8 3B 00
 * @sweep FFEF00 48 56 --step 2 --set8 FFEF00 00 --set8 FFEF01 00 --set8 0C 00 --set8 0D 02 --set8 FFEF0C 00 --set8 FFEF0D 02 --setreg D7 80
 * @sweep 0C 0 6 --step 2 --set8 0C 00 --set8 0D 00 --set8 FFEF0C 00 --set8 FFEF0D 06 --set8 FFEF00 00 --set8 FFEF01 02 --setreg D7 80
 * @sweep 0C 0 0 --set8 A8 00 --set8 A9 05 --set8 0C 00 --set8 0D 04 --set8 FFEF0C 00 --set8 FFEF0D 04 --set8 FFEF00 00 --set8 FFEF01 02 --setreg D7 80
 * @mutant s/(buttons \& 0x80u)/(buttons \& 0x40u)/
 * @mutant s/(count \& 0x30u)/(count \& 0x20u)/
 * @mutant s/+ 0x007E0000u, text/+ 0x007C0000u, text/
 * @mutant s/if (sor2_r8(OTHER_MODE) == 0u) {/if (1) {/
 * @mutant s/OBJ_STATE) < STATE_LIMIT/OBJ_STATE) <= STATE_LIMIT/
 * @mutant s/OBJ_KIND) == 8u)/OBJ_KIND) == 10u)/
 * @mutant s/OBJ_KIND) + 2u)/OBJ_KIND) + 4u)/
 * @mutant s/- 0x00020000u/- 0x00010000u/
 * @mutant s/cmd + 0x00FC0000u/cmd + 0x00FE0000u/
 * @mutant s/sor2_w16(self + OBJ_BAR_HEALTH, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_player_wait_start(in->a[2], in->a[1], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B558u, call, "sor2_player_wait_start", 2u)
