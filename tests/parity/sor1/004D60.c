/*
 * $004D60 sor1_panel_score: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 04 --set8 FFFF0A 99 --set8 FFFF0B 99 --set8 FFFF26 00 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 05 --set8 FFFF0A 00 --set8 FFFF0B 05 --set8 FFFF26 00 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 12 --set8 FFFF0A 34 --set8 FFFF0B 56 --set8 FFFF26 01 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF08 00 --set8 FFFF09 98 --set8 FFFF0A 76 --set8 FFFF0B 54 --set8 FFFF26 02 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF10 00 --set8 FFFF11 04 --set8 FFFF12 99 --set8 FFFF13 99 --set8 FFFF27 00 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFFF10 00 --set8 FFFF11 05 --set8 FFFF12 00 --set8 FFFF13 00 --set8 FFFF27 00 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFFF10 00 --set8 FFFF11 12 --set8 FFFF12 34 --set8 FFFF13 56 --set8 FFFF27 01 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFFF10 00 --set8 FFFF11 98 --set8 FFFF12 76 --set8 FFFF13 54 --set8 FFFF27 02 --set8 FFFF20 03 --set8 FFFF23 03 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFB880
 * @mutant s/0xFFFFFFF0u/0xFFFFFFFFu/
 * @mutant s/sor1_r32(score) >= /sor1_r32(score) > /
 * @mutant s/given \* 4u/given * 0u/
 * @mutant s/given + 1u/given + 2u/
 * @mutant s/0xBEu/0xBDu/
 * @mutant s/0xFFFF21u : 0xFFFF24u/0xFFFF24u : 0xFFFF21u/
 * @mutant s/0u);$/1u);/
 * @mutant s/    sor1_panel_counts(player);/    ;/
 * @mutant s/0xFF6012u : 0xFF6046u/0xFF6012u : 0xFF6044u/
 * @mutant s/0x07DBu + (digits >> 4)/0x07DAu + (digits >> 4)/
 * @mutant s/0x07DBu + (digits \& 0x0Fu)/0x07DBu + (digits \& 0x07u)/
 * @mutant s/i <= 3u; i++, cell/i <= 2u; i++, cell/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_panel_score(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004D60u, call, "sor1_panel_score", 0u)
