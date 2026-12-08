/*
 * The per-frame object pass and the placing of linked objects (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_X = 0x02u,          /* position, long: X */
    OBJ_Y = 0x06u,          /* position, long: Y */
    OBJ_SET = 0x0Cu,        /* animation set */
    OBJ_ANIM = 0x0Eu,       /* animation; bit 0 the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0: faces left */
    OBJ_FRAME = 0x18u,      /* frame of the animation */
    OBJ_VISIBLE = 0x1Eu,    /* bit 4 */
    OBJ_CHILD = 0x1Fu,      /* small objects: the next one drawn, as an index */
    OBJ_SHADOW_X = 0x20u,   /* long */
    OBJ_SHADOW_Y = 0x24u,   /* long */
    OBJ_LINKED = 0x32u,     /* bit 0: has a linked object */
    OBJ_LINK = 0x34u,       /* long: the linked object */
    OBJ_LINK_SET = 0x38u,   /* the linked object's animation set */
    OBJ_OFFSET_X = 0x5Au,   /* long */
    OBJ_OFFSET_Y = 0x5Eu,   /* long */
    LINK_SETS = 0x011024u,  /* per animation set: a word offset from itself */
};

static inline uint32_t sx16(uint16_t v) { return (uint32_t)(int32_t)(int16_t)v; }

static uint16_t rom16(uint32_t addr) { return sor2_be16(sor2_data(addr, 2u)); }

/*
 * @routine $01101A
 *
 * Place the linked object of `obj` (A5), when bit 0 of its +$32 is set:
 * the object at the long +$34. Its animation set becomes obj's +$38; a
 * table per obj's animation set (from $011024) gives, for obj's animation
 * (+$0E, even) and frame (+$18), a record whose bytes -4, -3, -2 are an X
 * offset, a Y offset and flags. A zero table word or negative flags hide
 * the linked object (clear bit 4 of +$1E). Otherwise it takes obj's shadow
 * position, offsets (bytes << 16, X negated when obj faces left, plus obj's
 * +$5A/+$5E), animation from the flags (doubled; bit 0 when obj faces
 * left; bit 4 moves it a unit; bit 5 turns it), and position offset plus
 * shadow position, and is made visible. It returns the D2 it leaves
 * (`d2` is the caller's): unchanged when not linked; D2.W = 0 (the table
 * word) or the record offset when hidden, the upper word kept; else all
 * of it the linked object's new Y (+$06, the ADD.L at $01110A). Its only
 * caller, $020BDC, returns that D2 (the area set-ups read its upper word,
 * sor2_area_setup); it reads no other register it leaves.
 */
uint32_t sor2_place_linked(uint32_t obj, uint32_t d2) {
    if ((sor2_r8(obj + OBJ_LINKED) & 0x01u) == 0u) {
        return d2;
    }
    const uint32_t link = sor2_r32(obj + OBJ_LINK);
    sor2_w16(link + OBJ_SET, sor2_r16(obj + OBJ_LINK_SET));
    uint32_t table = LINK_SETS + sx16(sor2_r16(obj + OBJ_SET));
    table += sx16(rom16(table));
    uint16_t anim = (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu);
    uint16_t at = rom16(table + sx16(anim));
    if (at == 0u) {
        sor2_w8(link + OBJ_VISIBLE, (uint8_t)(sor2_r8(link + OBJ_VISIBLE) & ~0x10u));
        return d2 & 0xFFFF0000u;
    }
    at = (uint16_t)(at + anim + 4u * sor2_r16(obj + OBJ_FRAME));
    const uint32_t record = table + sx16(at);
    const uint8_t flags = *sor2_data(record - 2u, 1u);
    if ((flags & 0x80u) != 0u) {
        sor2_w8(link + OBJ_VISIBLE, (uint8_t)(sor2_r8(link + OBJ_VISIBLE) & ~0x10u));
        return (d2 & 0xFFFF0000u) | at;
    }
    const uint8_t *off = sor2_data(record - 4u, 2u);
    uint32_t x = (uint32_t)(uint16_t)(int16_t)(int8_t)off[0] << 16;
    uint32_t y = (uint32_t)(uint16_t)(int16_t)(int8_t)off[1] << 16;
    anim = (uint16_t)(flags * 2u);
    if ((sor2_r8(obj + OBJ_FACING) & 0x01u) != 0u) {
        x = 0u - x;
        anim |= 0x01u;
    }
    sor2_w32(link + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X));
    sor2_w32(link + OBJ_SHADOW_Y, sor2_r32(obj + OBJ_SHADOW_Y));
    x += sor2_r32(obj + OBJ_OFFSET_X);
    y += sor2_r32(obj + OBJ_OFFSET_Y);
    if ((anim & 0x10u) != 0u) {
        anim &= (uint16_t)~0x10u;
        sor2_w32(link + OBJ_SHADOW_Y, sor2_r32(link + OBJ_SHADOW_Y) - 0x10000u);
        y += 0x10000u;
    }
    sor2_w32(link + OBJ_OFFSET_X, x);
    sor2_w32(link + OBJ_OFFSET_Y, y);
    if ((anim & 0x20u) != 0u) {
        anim = (uint16_t)((((uint16_t)(anim & ~0x20u) + 8u) & 0x0Fu) ^ 0x01u);
    }
    sor2_w16(link + OBJ_ANIM, anim);
    sor2_w32(link + OBJ_X, x + sor2_r32(link + OBJ_SHADOW_X));
    d2 = y + sor2_r32(link + OBJ_SHADOW_Y);
    sor2_w32(link + OBJ_Y, d2);
    sor2_w8(link + OBJ_VISIBLE, (uint8_t)(sor2_r8(link + OBJ_VISIBLE) | 0x10u));
    return d2;
}

enum {
    PASS_RUNNING = 0xFFFFFC6Cu, /* byte: set on entry; cleared after backward markers */
    FRAME_COUNT = 0xFFFFFC11u,  /* byte: bit 0 selects the marker order */
    OBJECTS_ON = 0xFFFFFC17u,   /* byte: nonzero when there are objects to draw */
    PAUSED = 0xFFFFFC3Fu,       /* byte */
    PRIORITY = 0xFFFFFC5Eu,     /* word: sprite priority */
    DRAW_ORDER_END = 0xFFFFFCFCu, /* the 14 large objects' offsets end here */
    LARGE = 0xFFFFEF00u,        /* 8 objects, $100 apart (players and enemies) */
    MEDIUM = 0xFFFFF700u,       /* 6 objects, $80 apart */
    SMALL = 0xFFFFFA00u,        /* 16 objects, $20 apart: 3, then 13 at $FFFA60 */
    SMALL_REST = 0xFFFFFA60u,
};

static void each(uint32_t first, uint32_t stride, unsigned count, void (*fn)(uint32_t)) {
    for (unsigned i = 0; i < count; i++) fn(first + i * stride);
}

/* $020D0E for `obj`, then for each small object its +$1F names while that
 * byte is positive. */
static void draw_with_children(uint32_t obj) {
    sor2_build_sprites(obj);
    for (uint8_t child = sor2_r8(obj + OBJ_CHILD); child != 0u && (child & 0x80u) == 0u;
         child = sor2_r8(obj + OBJ_CHILD)) {
        obj = SMALL + ((uint32_t)child << 5);
        sor2_build_sprites(obj);
    }
}

/*
 * @routine $020BDC
 *
 * The per-frame object pass: sets $FFFC6C; when $FFFC17 is nonzero,
 *  1. the three small objects at $FFFA00, animated ($020DF4) and drawn
 *     ($020D0E) with $FFFC3F cleared and $FFFC5E = $8000, both put back
 *     after (the original keeps them on its stack, below its entry A7);
 *  2. the effect sprites ($021E98) of the 8 large and the 6 medium objects;
 *  3. animation of the 13 other small objects, the 8 large ones (each
 *     followed by placing its linked object, $01101A) and the 6 medium;
 *  4. the draw order sorted ($021F6A), then the 14 entries drawn back to
 *     front from $FFFCFA (a word offset of the object's +$24 from $FFEF00),
 *     each followed by the small objects its +$1F chain names;
 *  5. the small objects at $FFFA60 whose +$1F is zero drawn;
 *  6. the marker sprites ($021DD8) of the 8 large objects: forwards, or
 *     backwards from $FFF600 when bit 0 of $FFFC11 is set, which also
 *     clears $FFFC6C.
 * It returns D2 (`d2` is its caller's) as the last $01101A leaves it:
 * only $01101A writes D2's upper word here, so that is the 68000's; the
 * word writes of $020D0E, $021DD8 and $021E98 to D2.W are not modelled.
 * Its caller ($001A18) passes it on (sor2_wait_frames_left); it reads no
 * other register it leaves.
 */
uint32_t sor2_object_pass(uint32_t d2) {
    sor2_w8(PASS_RUNNING, 0xFFu);
    if (sor2_r8(OBJECTS_ON) == 0u) {
        return d2;
    }
    const uint8_t paused = sor2_r8(PAUSED);
    sor2_w8(PAUSED, 0u);
    const uint16_t priority = sor2_r16(PRIORITY);
    sor2_w16(PRIORITY, 0x8000u);
    for (unsigned i = 0; i < 3u; i++) {
        sor2_animate(SMALL + 0x20u * i);
        sor2_build_sprites(SMALL + 0x20u * i);
    }
    sor2_w16(PRIORITY, priority);
    sor2_w8(PAUSED, paused);

    each(LARGE, 0x100u, 8u, sor2_effect_sprite);
    each(MEDIUM, 0x80u, 6u, sor2_effect_sprite);

    each(SMALL_REST, 0x20u, 13u, sor2_animate);
    for (unsigned i = 0; i < 8u; i++) {
        sor2_animate(LARGE + 0x100u * i);
        d2 = sor2_place_linked(LARGE + 0x100u * i, d2);
    }
    each(MEDIUM, 0x80u, 6u, sor2_animate);

    sor2_sort_draw_order();
    for (uint32_t entry = DRAW_ORDER_END - 2u; entry >= DRAW_ORDER_END - 28u; entry -= 2u) {
        draw_with_children(LARGE + sx16(sor2_r16(entry)) - 0x24u);
    }
    for (unsigned i = 0; i < 13u; i++) {
        const uint32_t obj = SMALL_REST + 0x20u * i;
        if (sor2_r8(obj + OBJ_CHILD) == 0u) sor2_build_sprites(obj);
    }

    if ((sor2_r8(FRAME_COUNT) & 0x01u) == 0u) {
        each(LARGE, 0x100u, 8u, sor2_marker_sprite);
    } else {
        for (unsigned i = 0; i < 8u; i++) sor2_marker_sprite(MEDIUM - 0x100u - 0x100u * i);
        sor2_w8(PASS_RUNNING, 0u);
    }
    return d2;
}
