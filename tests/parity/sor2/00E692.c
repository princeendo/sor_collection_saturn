/*
 * $00E692 sor2_enemy_blink_out: the enemy in A2. Its dispatcher reads
 * no register it leaves; work RAM is compared. Sounds $020A, $020B and
 * $0217 read the Z80 bus in the driver; those captures replay and are
 * compared since 2026-12-07 (the third sweep takes kind $10's first
 * frame).
 * A boss (+$DE bit 2) waits a frame ($001A5E) first, so its replays stop
 * there: its count-down end (the last-enemy test $00E508) is not checked.
 *
 * @every 60
 * @sweep FFFC22 0 0 --set8 DE 02 --set8 3A 00 --set8 3B 01
 * @sweep FFFC22 0 0 --set8 0C 00 --set8 0D 32 --set8 DE 02 --set8 3A 00 --set8 3B 01 --set8 FFFCC9 FF
 * @sweep FFFC22 0 0 --set8 0C 00 --set8 0D 10 --set8 DE 00 --set8 3A 00 --set8 3B 05
 * @mutant s/bit8(self + OBJ_3B, 0x02u)/bit8(self + OBJ_3B, 0x04u)/
 * @mutant s/sor2_w16(self + OBJ_3A, n);/sor2_w16(self + OBJ_3A, (uint16_t)(n + 1u));/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_1E, 0u);/sor2_w8(self + OBJ_FLAGS_1E, 1u);/
 * @mutant s/sor2_w8(NO_INPUT, 0u);/sor2_w8(NO_INPUT, 1u);/
 * @mutant s/uint16_t sound = 0x0217u;/uint16_t sound = 0x0218u;/
 * @mutant s/\& 1u) + 0x020Au)/\& 1u) + 0x020Cu)/
 * @mutant s/if (!seen \&\& !is_boss(self)) {/if (!is_boss(self)) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_blink_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E692u, call, "sor2_enemy_blink_out", 2u)
