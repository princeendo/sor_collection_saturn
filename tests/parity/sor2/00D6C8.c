/*
 * $00D6C8 sor2_player_move_bounded: the player in A2. The stage frame's
 * area flow reads the D6.W ($004B18's count for the y move) and D7.W
 * (FC44 * 8) it leaves, compared here with the A6 it keeps and the D3.B
 * it leaves (the pinned flag, or the y move's $0053EA's), which $0077D4
 * passes on for a player not in play; its callers read no other register
 * or flag it leaves; work RAM is compared.
 *
 * The first two sweeps move the route's players around the screen's edges
 * and the section's top. The others fix the scroll (FC22 0: the screen is
 * x 16 to $130), the x speed and fraction (0), the section (FC42, FC44)
 * and the position, so each edge is met exactly: the floor; the screen's
 * left and right; a hard left edge at $80 (FC42 8, FC44 6); the first
 * wall's edge $48 - 2 * (y - $B8) = $38 at y $C0 (FC42 6, FC44 4); the
 * second wall's $F8 + 2 * (y - $B8) = $108 (FC42 6, FC44 10); the second
 * wall's raised top $198 once x is at $508 (FC42 0, FC44 2, screen $510 to
 * $630); and a held object ($FFF780, +$49 bit 5) in both facings.
 * Moving up (+$44 -1) shows whether y was kept by a wall. Every first-wall
 * record has the same top at +0 and +2, so that choice is not checked.
 *
 * @every 48
 * @sweep 20 -320 320 --step 64
 * @sweep 24 -128 128 --step 32 --set8 44 FF --set8 45 FF
 * @sweep 24 -48 48 --step 8 --set8 FFFC26 00 --set8 FFFC27 00 --set8 24 00 --set8 25 D8 --set8 26 00 --set8 27 00 --set8 44 00 --set8 45 00 --set8 46 00 --set8 47 00 --max 48
 * @sweep 20 -32 32 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 00 --set8 20 00 --set8 21 10 --max 48
 * @sweep 20 -32 32 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 00 --set8 20 01 --set8 21 30 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F7 --set8 89 80 --max 48
 * @sweep 20 -64 32 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 08 --set8 FFFC44 00 --set8 FFFC45 06 --set8 20 00 --set8 21 80 --set8 44 FF --set8 45 FF --max 48
 * @sweep 20 -64 32 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 06 --set8 FFFC44 00 --set8 FFFC45 04 --set8 20 00 --set8 21 38 --set8 24 00 --set8 25 C0 --set8 44 FF --set8 45 FF --max 48
 * @sweep 20 -32 64 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 06 --set8 FFFC44 00 --set8 FFFC45 0A --set8 20 01 --set8 21 08 --set8 24 00 --set8 25 C0 --set8 44 FF --set8 45 FF --max 48
 * @sweep 24 -16 16 --step 8 --set8 FFFC22 FB --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 42 00 --set8 43 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 02 --set8 20 05 --set8 21 08 --set8 24 01 --set8 25 98 --set8 44 FF --set8 45 FF --max 48
 * @sweep 20 -32 0 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 00 --set8 20 00 --set8 21 10 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F7 --set8 89 80 --set8 FFF78F 00 --max 48
 * @sweep 20 -32 0 --step 8 --set8 FFFC22 00 --set8 FFFC23 00 --set8 22 00 --set8 23 00 --set8 40 00 --set8 41 00 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 00 --set8 20 00 --set8 21 10 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F7 --set8 89 80 --set8 FFF78F 01 --max 48
 * @mutant s/scroll + 0x10u/scroll + 0x11u/
 * @mutant s/scroll + 0x130u/scroll + 0x12Fu/
 * @mutant s/(flags \& 4u) != 0u/(flags \& 4u) == 0u/
 * @mutant s/if (xi < from) {/if (xi <= from) {/
 * @mutant s/edge < right \&\& xi <= edge/edge < right \&\& xi < edge/
 * @mutant s/!at_left \&\& xi <= left/!at_left \&\& xi < left/
 * @mutant s/if (xi >= edge) {/if (xi > edge) {/
 * @mutant s/!at_right \&\& xi >= right/!at_right \&\& xi > right/
 * @mutant s/sor2_w32(self + speed, 0u);/(void)speed;/
 * @mutant s/sor2_w32(self + pos, old);/(void)old;/
 * @mutant s/HOLD_GAP_TURNED : HOLD_GAP_SAME/HOLD_GAP_SAME : HOLD_GAP_TURNED/
 * @mutant s/(sor2_r8(self + 0x49u) \& 0x20u)/(sor2_r8(self + 0x49u) \& 0x10u)/
 * @mutant s/+ 0xD8u)/+ 0xD9u)/
 * @mutant s/if (pinned) yi/if (!pinned) yi/
 * @mutant s/(int16_t)bound(rec, 0xAu) <= now/(int16_t)bound(rec, 0xAu) > now/
 * @mutant s/} else if ((flags \& 2u)/} else if ((flags \& 8u)/
 * @mutant s/<< 3);/<< 2);/
 * @mutant s/return (uint16_t)(5u - ((touched - 0xFFFFF700u) >> 7));/return 0xFFFFu;/
 * @mutant s/if (touched == 0u) return 0xFFFFu;/if (touched == 0u) return 0u;/
 * @mutant s/d3 = pinned ? 0xFFu : 0x00u;/d3 = 0x00u;/
 * @mutant s/    in.d3 = d3;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_player_move_bounded(in->a[2], sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_D3 | SOR2_LEFT_D6 | SOR2_LEFT_D7 | SOR2_LEFT_A6);
}

SOR2_PARITY_ENTRY(0x00D6C8u, call, "sor2_player_move_bounded", 2u)
