/*
 * $010840 sor1_play_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 01 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 80 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 80 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFF00 00 --set8 FFFF01 14
 * @sweep FFFF00 0 0 --set8 FFFF2A 80 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFF00 00 --set8 FFFF01 14
 * @through-waits
 * @unreplayable
 * @dead $FFF600 $FFF7FF
 * @mutant s/F2Au) != 0u) {/F2Au) == 0u) {/
 * @mutant s/F2Au) != 0u) {/F2Au) != 1u) {/
 * @mutant s/ki(0x01CAECu, 0/ki(0x1CAEDu, 0/
 * @mutant s/ - 2u));/ - 3u));/
 * @mutant s/    sor1_w16(FADE, 0x40u);/    sor1_w16(FADE, 0x41u);/
 * @mutant s/    sor1_w16(0xFFFB58u, 0x5Au);/    sor1_w16(0xFFFB58u, 0x5Bu);/
 * @mutant s/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 3u));/
 * @mutant s/DE) - 2u)/DE) + 2u)/
 * @mutant s/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) + 2u));/    sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) - 2u));/
 * @mutant s/^        sor1_play_open();$//
 * @mutant s/^        sor1_players_start();$//
 * @mutant s/^        sor1_stage_music();$//
 * @mutant s/^        sor1_kosinski(0x01CAECu, 0xFF7000u);$//
 * @mutant s/^        sor1_w16(MODE, (uint16_t)(sor1_r16(MODE) - 2u));$//
 * @mutant s/r8(0xFFFF2Au) !/r8(0xFFFF2Cu) !/
 * @mutant s/u, 0xFF7000u);/u, 0xFF7002u);/
 * @mutant s/    sor1_w16(0xFFFB58u, 0x5Au);/    sor1_w16(0xFFFB5Au, 0x5Au);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_play_start();
    return true;
}

SOR1_PARITY_ENTRY(0x010840u, call, "sor1_play_start", 0u)
