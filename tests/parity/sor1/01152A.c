/*
 * $01152A sor1_blocks_send: no argument (A2 and A3 are the ports), no result.
 *
 * @sweep FFFF00 0 0 --set8 FFED80 00 --set8 FFED81 00 --set8 FFED84 FF --set8 FFED85 FF --set8 FFED86 D8 --set8 FFED87 00 --set8 FFED88 00 --set8 FFED89 02 --set8 FFED8A 00 --set8 FFED8B 01 --set8 FFED8C 71 --set8 FFED8D 00 --set8 FFED8E FF --set8 FFED8F FF --set8 FFED90 D8 --set8 FFED91 04 --set8 FFED92 00 --set8 FFED93 00 --set8 FFED94 00 --set8 FFED95 00 --set8 FFED96 73 --set8 FFED97 00 --set8 FFD800 11 --set8 FFD801 11 --set8 FFD802 22 --set8 FFD803 22 --set8 FFD804 33 --set8 FFD805 33 --set8 FFD806 44 --set8 FFD807 44 --setreg A2 C00000 --setreg A3 C00004
 * @sweep FFFF00 0 0 --set8 FFED80 00 --set8 FFED81 01 --set8 FFED84 FF --set8 FFED85 FF --set8 FFED86 D8 --set8 FFED87 00 --set8 FFED88 00 --set8 FFED89 02 --set8 FFED8A 00 --set8 FFED8B 01 --set8 FFED8C 71 --set8 FFED8D 00 --set8 FFED8E FF --set8 FFED8F FF --set8 FFED90 D8 --set8 FFED91 04 --set8 FFED92 00 --set8 FFED93 00 --set8 FFED94 00 --set8 FFED95 00 --set8 FFED96 73 --set8 FFED97 00 --set8 FFD800 11 --set8 FFD801 11 --set8 FFD802 22 --set8 FFD803 22 --set8 FFD804 33 --set8 FFD805 33 --set8 FFD806 44 --set8 FFD807 44 --setreg A2 C00000 --setreg A3 C00004
 * @sweep FFFF00 0 0 --set8 FFED80 00 --set8 FFED81 02 --set8 FFED84 FF --set8 FFED85 FF --set8 FFED86 D8 --set8 FFED87 00 --set8 FFED88 00 --set8 FFED89 02 --set8 FFED8A 00 --set8 FFED8B 01 --set8 FFED8C 71 --set8 FFED8D 00 --set8 FFED8E FF --set8 FFED8F FF --set8 FFED90 D8 --set8 FFED91 04 --set8 FFED92 00 --set8 FFED93 00 --set8 FFED94 00 --set8 FFED95 00 --set8 FFED96 73 --set8 FFED97 00 --set8 FFD800 11 --set8 FFD801 11 --set8 FFD802 22 --set8 FFD803 22 --set8 FFD804 33 --set8 FFD805 33 --set8 FFD806 44 --set8 FFD807 44 --setreg A2 C00000 --setreg A3 C00004
 * @mutant s/0xFFED80u, 0u/0xFFED80u, 1u/
 * @mutant s/i < count; i++, block/i <= count; i++, block/
 * @mutant s/block += 10u/block += 8u/
 * @mutant s/<< 16 | 3u/<< 16 | 2u/
 * @mutant s/block + 4u), last_row = sor1_r16(block + 6u)/block + 6u), last_row = sor1_r16(block + 4u)/
 * @mutant s/command += 0x800000u) {$/command += 0x400000u) {/
 * @mutant s/row <= last_row; row++, command/row < last_row; row++, command/
 * @mutant s/x <= last_column; x++, cells/x < last_column; x++, cells/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_blocks_send();
    return true;
}

SOR1_PARITY_ENTRY(0x01152Au, call, "sor1_blocks_send", 0u)
