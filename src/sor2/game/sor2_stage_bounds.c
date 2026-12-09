/*
 * SoR2 native game logic: a player moves by its speed, kept inside the
 * screen and the stage's walls.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

#define BOUNDS_TABLE 0x00D890u /* per stage: a word offset to its sections */
#define HOLD_GAP_SAME 0x005692u /* hold distance by kind, same facing */
#define HOLD_GAP_TURNED 0x00561Au /* hold distance by kind, other facing */

/* Word `off` of the section's bounds record (signed compares use int16_t). */
static uint16_t bound(uint32_t rec, uint32_t off) { return sor2_be16(sor2_data(rec + off, 2u)); }

/* Write a position (+$20 x or +$24 y, long) and its screen copy (+$02 or
 * +$06, the position plus +$5A or +$5E), clear the speed (+$40 or +$44),
 * and put the old position back when the object then touches one of the
 * six objects at $FFF700 ($004B18). Returns the D6.W $004B18 leaves: its
 * count down from 5 at the object touched (5 - its index), else $FFFF
 * (a player is below $FFF700, so the loop always runs). `d3` takes the
 * D3.B $004B18's last $0053EA leaves. */
static uint16_t move_axis(uint32_t self, uint32_t pos, uint32_t screen, uint32_t shift, uint32_t speed, uint32_t value,
                          uint8_t *d3) {
    const uint32_t old = sor2_r32(self + pos);
    sor2_w32(self + pos, value);
    sor2_w32(self + screen, value + sor2_r32(self + shift));
    sor2_w32(self + speed, 0u);
    const uint32_t touched = sor2_find_touching_d3(self, d3);
    if (touched == 0u) return 0xFFFFu;
    sor2_w32(self + pos, old);
    sor2_w32(self + screen, old + sor2_r32(self + shift));
    return (uint16_t)(5u - ((touched - 0xFFFFF700u) >> 7));
}

/*
 * @routine $00D6C8
 *
 * The player in `self` (A2) moves by its speed (+$40 x, +$44 y; 16.16),
 * clamped, then the speed is cleared. Called from $00CEE8 and as the tail
 * of $00B4CC. It returns the D3.B, D6.W and D7.W it leaves (`in` for A6):
 * D7.W = FC44 * 8 and D6.W = $004B18's count for the y move (the x
 * move's is saved and restored), which the stage frame's area flow
 * reads; D3.B the pinned flag (SF/ST D3, $00 or $FF) unless the y move's
 * $004B18 runs $0053EA, which leaves self's +$6A there (doubled when its
 * d is not negative). $0077D4 passes D3.B on for a player not in play
 * (state $36 or more) to the next dispatcher (M2.2c-host, 1p-grapple tick
 * 23019). Its callers read no other register or flag it leaves.
 *
 * The section's record is $D890 + FC42, plus the word there, plus
 * FC44 * 8; its words are: +0 top, +2 top past a wall, +4/+6 the first
 * wall's x range, +8/+A the second wall's, +C flags (bit 0 first wall,
 * bit 2 the first wall is a hard left edge, bit 1 second wall).
 *
 * x: the screen is FC22 negated, plus 16 to plus $130. A hard left edge
 * pins x at +4 and skips the screen's left edge. A wall's edge leans with
 * depth: first wall +6 - 2 * (y - top), second wall +8 + 2 * (y - top);
 * it is used only when it lies left of the screen's right edge and x is
 * inside the wall's range on the wall's side. Being pinned by a wall
 * keeps y (below). When x was clamped and the player holds another
 * (+$49 bit 5), the held object at +$86 is moved to stay at its distance.
 *
 * y: moving down, the floor is FC26 + $D8. Moving up, the top is +0, or
 * +2 once x is at or right of the wall's start (+4 for the first wall,
 * +A for the second); a player pinned by a wall keeps its old y.
 */
sor2_left_t sor2_player_move_bounded(uint32_t self, sor2_left_t in) {
    const uint16_t scroll = (uint16_t)-sor2_r16(0xFFFFFC22u);
    const int16_t left = (int16_t)(uint16_t)(scroll + 0x10u);
    const int16_t right = (int16_t)(uint16_t)(scroll + 0x130u);
    bool pinned = false;  /* D3 */
    bool clamped = false; /* D5 */

    uint32_t rec = BOUNDS_TABLE + (uint32_t)(int32_t)(int16_t)sor2_r16(0xFFFFFC42u);
    rec += (uint32_t)(int32_t)(int16_t)bound(rec, 0u);
    in.d7 = (uint16_t)(sor2_r16(0xFFFFFC44u) << 3);
    rec += (uint32_t)(int32_t)(int16_t)in.d7;
    const uint16_t flags = bound(rec, 0xCu);
    const uint16_t top = bound(rec, 0u);

    const uint32_t x = sor2_r32(self + 0x20u) + sor2_r32(self + 0x40u);
    int16_t xi = (int16_t)(uint16_t)(x >> 16);
    bool at_left = false;
    if ((flags & 1u) != 0u) {
        const int16_t from = (int16_t)bound(rec, 4u);
        if ((flags & 4u) != 0u) {
            if (xi < from) {
                xi = from;
                pinned = true;
                at_left = true;
            }
        } else if (xi >= from && xi < (int16_t)bound(rec, 6u)) {
            const int16_t edge =
                (int16_t)(uint16_t)(bound(rec, 6u) - (uint16_t)((uint16_t)(sor2_r16(self + 0x24u) - top) * 2u));
            if (edge < right && xi <= edge) {
                xi = edge;
                pinned = true;
                clamped = true;
                at_left = true;
            }
        }
    }
    if (!at_left && xi <= left) {
        xi = left;
        clamped = true;
    }
    bool at_right = false;
    if ((flags & 2u) != 0u) {
        const int16_t from = (int16_t)bound(rec, 8u);
        if (xi >= from && xi < (int16_t)bound(rec, 0xAu)) {
            const int16_t edge =
                (int16_t)(uint16_t)(bound(rec, 8u) + (uint16_t)((uint16_t)(sor2_r16(self + 0x24u) - top) * 2u));
            if (edge < right) {
                at_right = true;
                if (xi >= edge) {
                    xi = edge;
                    pinned = true;
                    clamped = true;
                }
            }
        }
    }
    if (!at_right && xi >= right) {
        xi = right;
        clamped = true;
    }
    uint8_t d3 = 0u; /* the x move's D3 is saved and restored (MOVEM.W) */
    (void)move_axis(self, 0x20u, 0x02u, 0x5Au, 0x40u, (uint32_t)(uint16_t)xi << 16 | (x & 0xFFFFu), &d3);
    d3 = pinned ? 0xFFu : 0x00u;

    if (clamped && (sor2_r8(self + 0x49u) & 0x20u) != 0u) {
        const uint32_t held = sor2_r32(self + 0x86u);
        const uint16_t facing = sor2_r16(self + 0x0Eu);
        const uint32_t gaps = ((facing ^ sor2_r16(held + 0x0Eu)) & 1u) != 0u ? HOLD_GAP_TURNED : HOLD_GAP_SAME;
        const uint16_t at = (uint16_t)((uint16_t)((facing & 1u) + sor2_r16(self + 0x0Cu)) * 2u);
        const uint16_t gap = sor2_be16(sor2_data(gaps + (uint32_t)(int32_t)(int16_t)at, 2u));
        sor2_w16(held + 0x20u, (uint16_t)(sor2_r16(self + 0x20u) - gap));
    }

    const uint32_t y = sor2_r32(self + 0x24u) + sor2_r32(self + 0x44u);
    int16_t yi = (int16_t)(uint16_t)(y >> 16);
    if ((sor2_r16(self + 0x44u) & 0x8000u) == 0u) {
        const int16_t floor = (int16_t)(uint16_t)(sor2_r16(0xFFFFFC26u) + 0xD8u);
        if (yi >= floor) yi = floor;
    } else {
        int16_t limit = (int16_t)top;
        const int16_t now = (int16_t)sor2_r16(self + 0x20u);
        if ((flags & 1u) != 0u) {
            if ((int16_t)bound(rec, 4u) <= now) limit = (int16_t)bound(rec, 2u);
        } else if ((flags & 2u) != 0u) {
            if ((int16_t)bound(rec, 0xAu) <= now) limit = (int16_t)bound(rec, 2u);
        }
        if (pinned) yi = (int16_t)sor2_r16(self + 0x24u);
        if (yi <= limit) yi = limit;
    }
    in.d6 = move_axis(self, 0x24u, 0x06u, 0x5Eu, 0x44u, (uint32_t)(uint16_t)yi << 16 | (y & 0xFFFFu), &d3);
    in.d3 = d3;
    return in;
}
