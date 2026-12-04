/*
 * Object animation (M2.2b). Refactored from the EXP-0043 seed
 * (tools/host_ref/sor2_lifted_seed/sor2/sor2_020df4.c) with its register,
 * condition code and cycle bookkeeping removed.
 */
#include "sor2_game.h"

enum {
    PAUSED = 0xFFFC3Fu,
    ANIMATION_SETS = 0x020EACu, /* cartridge: a long per animation set */
};

enum {
    OBJ_ANIM_SET = 0x0Cu,
    OBJ_ANIM_REQUEST = 0x0Eu, /* bit 0 ignored */
    OBJ_ANIM_CURRENT = 0x10u,
    OBJ_SCRIPT = 0x12u,
    OBJ_FRAME_TIMER = 0x16u,
    OBJ_FRAME_COUNT = 0x18u,
    OBJ_SCRIPT_POS = 0x1Au,
    OBJ_FRAME_OFFSET = 0x1Cu,
    OBJ_FLAGS = 0x1Eu, /* bit 0 last frame shown, 1 held, 4 visible, 5 event pending,
                          7 frames carry event data */
    OBJ_EVENT_DATA = 0x3Cu,
    OBJ_STATE_BITS = 0x49u,
};

static int16_t sx16(uint16_t v) { return (int16_t)v; }

/* Start the frame at the object's script position. A script entry is a word
 * timer, a long frame pointer ($020D0E) and, with flag 7, event data. */
static void start_frame(uint32_t obj, uint32_t script) {
    const uint16_t position = sor2_r16(obj + OBJ_SCRIPT_POS);
    sor2_w16(obj + OBJ_FRAME_OFFSET, position);
    const uint32_t entry = script + (uint32_t)(int32_t)sx16(position);
    sor2_w16(obj + OBJ_FRAME_TIMER, sor2_be16(sor2_data(entry, 2u)));
    if ((obj & 0xFFFFu) < 0xFA00u) { /* the large objects below $FFFA00 */
        sor2_w8(obj + OBJ_STATE_BITS, (uint8_t)(sor2_r8(obj + OBJ_STATE_BITS) & ~0x02u));
    }
    const uint8_t flags = sor2_r8(obj + OBJ_FLAGS);
    if ((flags & 0x80u) != 0u) {
        sor2_w32(obj + OBJ_EVENT_DATA, entry + 6u);
        sor2_w16(obj + OBJ_SCRIPT_POS, (uint16_t)(sor2_r16(obj + OBJ_SCRIPT_POS) + 6u));
        sor2_w8(obj + OBJ_FLAGS, (uint8_t)(flags | 0x20u));
    }
}

/* Start animation `request` of the object's set at its first frame. */
static void start_animation(uint32_t obj, uint16_t request) {
    const uint16_t set = (uint16_t)((sor2_r16(obj + OBJ_ANIM_SET) & 0xFFFEu) * 2u);
    const uint32_t offsets = sor2_be32(sor2_data(ANIMATION_SETS + (uint32_t)(int32_t)sx16(set), 4u));
    sor2_w16(obj + OBJ_ANIM_CURRENT, request);
    const uint32_t slot = offsets + (uint32_t)(int32_t)sx16(request);
    const uint32_t script = slot + (uint32_t)(int32_t)sx16(sor2_be16(sor2_data(slot, 2u)));
    sor2_w32(obj + OBJ_SCRIPT, script);
    sor2_w16(obj + OBJ_FRAME_COUNT, sor2_be16(sor2_data(script, 2u)));
    sor2_w16(obj + OBJ_SCRIPT_POS, 2u);
    start_frame(obj, script);
}

/*
 * @routine $020DF4
 *
 * One animation tick for one object. Clears flag 0. An object with an
 * event pending (flag 5) is left alone; a hidden one (flag 4 clear) gets
 * current animation $FFFF, so a request is new once it shows again. A new
 * request (+$0E, bit 0 ignored, differs from +$10) starts that animation
 * from the set at +$0C (the long table at $020EAC). Otherwise, unless the
 * game is paused ($FFFC3F) or the animation is held (flag 1), the frame
 * timer counts down; at zero the next frame starts, and after the last
 * frame (+$18 reaches zero) the animation starts again. Its callers
 * ($020BDC) keep the object in their own loop; none reads a register it
 * leaves.
 */
void sor2_animate(uint32_t obj) {
    const uint8_t flags = (uint8_t)(sor2_r8(obj + OBJ_FLAGS) & ~0x01u);
    sor2_w8(obj + OBJ_FLAGS, flags);
    if ((flags & 0x20u) != 0u) {
        return;
    }
    if ((flags & 0x10u) == 0u) {
        sor2_w16(obj + OBJ_ANIM_CURRENT, 0xFFFFu);
        return;
    }
    const uint16_t request = (uint16_t)(sor2_r16(obj + OBJ_ANIM_REQUEST) & 0xFFFEu);
    if (request != sor2_r16(obj + OBJ_ANIM_CURRENT)) {
        start_animation(obj, request);
        return;
    }
    if (sor2_r8(PAUSED) != 0u || (flags & 0x02u) != 0u) {
        return;
    }
    const uint16_t timer = sor2_r16(obj + OBJ_FRAME_TIMER);
    sor2_w16(obj + OBJ_FRAME_TIMER, (uint16_t)(timer - 1u));
    if (timer != 1u) {
        return;
    }
    const uint16_t frames = sor2_r16(obj + OBJ_FRAME_COUNT);
    sor2_w16(obj + OBJ_FRAME_COUNT, (uint16_t)(frames - 1u));
    if (frames == 1u) {
        start_animation(obj, request);
        return;
    }
    const uint16_t position = sor2_r16(obj + OBJ_SCRIPT_POS);
    sor2_w16(obj + OBJ_SCRIPT_POS, (uint16_t)(position + 6u));
    start_frame(obj, sor2_r32(obj + OBJ_SCRIPT));
}

/* One axis of $010F0C: base += push; push = 0; position = base + offset
 * (16.16 longs). Returns the position. */
static uint32_t move_axis(uint32_t obj, uint32_t base_at, uint32_t push_at, uint32_t offset_at,
                          uint32_t position_at) {
    const uint32_t base = sor2_r32(obj + base_at) + sor2_r32(obj + push_at);
    sor2_w32(obj + base_at, base);
    const uint32_t position = base + sor2_r32(obj + offset_at);
    sor2_w32(obj + position_at, position);
    sor2_w32(obj + push_at, 0u);
    return position;
}

/*
 * @routine $010F0C
 *
 * Move an object by its speed, X then Y: its own position (+$20, +$24)
 * gains this frame's push (+$40, +$44, then cleared), and the drawn
 * position (+$02, +$06) is that plus an offset (+$5A, +$5E). Returns the Y
 * position written, which the 68000 routine leaves in D0: the loop at
 * $010B42 restores D0 at once, but $011C88 tail-calls this routine, so its
 * own callers may read it.
 */
uint32_t sor2_move_by_speed(uint32_t obj) {
    (void)move_axis(obj, 0x20u, 0x40u, 0x5Au, 0x02u);
    return move_axis(obj, 0x24u, 0x44u, 0x5Eu, 0x06u);
}
