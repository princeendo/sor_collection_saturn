/*
 * $020BDC: the per-frame object pass (EXP-0045). Animates every object and
 * builds the frame's sprite buffer, calling the native routines of EXP-0043
 * as C functions.
 *
 * Sets the byte at $FFFC6C to $FF. When $FFFC17 is zero (no objects to
 * draw) returns at once. Otherwise, in this order:
 *  1. the three small objects at $FFFA00 ($20 apart): an animation tick
 *     (020DF4) and their sprites (020D0E), with the pause byte $FFFC3F
 *     cleared and the sprite priority word $FFFC5E set to $8000; both are
 *     saved on the stack first and put back after;
 *  2. the effect sprite (021E98) of the 8 large objects at $FFEF00 ($100
 *     apart), then of the 6 at $FFF700 ($80 apart);
 *  3. an animation tick for the 13 small objects at $FFFA60, then for the 8
 *     large objects, each followed by a JSR to $01101A, then for the 6 at
 *     $FFF700;
 *  4. the draw order sorted by depth (021F6A), then the sprites of the 14
 *     large objects in that order, back to front from $FFFCFA: an entry is
 *     an object offset (+$24, from $FFEF00). An object whose byte +$1F is
 *     positive names a small object at $FFFA00 + 32 * that byte, drawn right
 *     after it, and that object's +$1F the next, until one is not positive
 *     (EXP-0088: the whole-game `air` route runs it around frame 132,000);
 *  5. the sprites of the 13 small objects at $FFFA60 whose +$1F is zero;
 *  6. the marker sprite (021DD8) of the 8 large objects, forwards from
 *     $FFEF00 when bit 0 of the frame counter $FFFC11 is clear, else
 *     backwards from $FFF600, in which case $FFFC6C is cleared at the end.
 *     ($FFFC6C is read by no code that ran on the route.)
 *
 * $01101A tests bit 0 of the object's +$32 and returns when it is clear;
 * when it is set (a linked object, EXP-0057's route to Jack) the native
 * $01101A is called as C (EXP-0058). Until EXP-0088 the pass handed itself
 * back at entry when an object of the draw order had a positive +$1F; it
 * now draws the linked objects itself. (The paths that run them as 68000
 * code from inside the pass, $01101A by nat_call and the rest from $020CA6
 * by nat_tail, are kept for SOR2_FORCE, which replays them at equivalent
 * points.)
 *
 * Needs: A7 in work RAM; otherwise the CPU faults.
 *
 * Registers left as the original leaves them: when the pass runs, D6.W =
 * $FFFF, A4 = $FFFFFCE0, A5 past the last marker object ($FFFFF700
 * forwards, $FFFFEE00 backwards), D0.B the +$1F byte of the last small
 * object, and the rest as the routines it calls leave them.
 *
 * Stack: as the original's frame below its return address slot (A7 - 4 at
 * the hook, which pushes no return address): the saved pause byte at
 * A7 - 6 and priority word at A7 - 8, and $01101A runs with A7 - 4, so its
 * return address goes where the original's JSR puts it.
 *
 * Condition codes: as the original leaves them: from TST.B $FFFC17 when the
 * pass does not run, else from the last marker sprite routine.
 *
 * Cycles: the original's instruction times summed per path, the calls
 * included (BSR 18 and RTS 16 around each native body).
 */
#include "../native.h"
#include "sor2.h"

enum {
    PASS_RUNNING = 0xFC6Cu, /* byte set to $FF on entry */
    OBJECTS_ON = 0xFC17u,   /* byte: nonzero when there are objects to draw */
    FRAME_COUNT = 0xFC11u,  /* byte: bit 0 selects the marker order */
    PAUSED = 0xFC3Fu,
    PRIORITY = 0xFC5Eu,
    DRAW_ORDER_END = 0xFFFFFCFCu,
    LARGE = 0xFFFFEF00u,
    MEDIUM = 0xFFFFF700u,
    SMALL = 0xFFFFFA00u,
    SMALL_REST = 0xFFFFFA60u,
    MARKERS_BACK = 0xFFFFF600u,
    ENTRY = 0x00020BDCu,
    CHECK_HELD = 0x0001101Au,  /* native (EXP-0058); called as C */
    FALLBACK = 0x00020CA6u,    /* the positive +$1F path of step 4 */
    NEXT_LARGE = 0x00020CB8u,  /* step 4's DBF */
};

/*
 * Under SOR2_FORCE (sor2.h) every $01101A call runs on the interpreter, and
 * so does the rest of the pass from step 4's first DBF.
 */

/* A BSR to a native routine and its RTS, around the routine's body. */
enum { CALL = 18u + 16u };

typedef uint32_t (*object_fn)(m68k_t *cpu);

/* MOVE (or TST) of a value with flags `nz`: N Z from it, V C clear, X kept. */
static inline void move_ccr(m68k_t *cpu, unsigned nz) {
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nz);
}

/*
 * MOVE.W #count-1,D6; LEA first,A5; then for each of `count` objects
 * `stride` apart: BSR fn; LEA stride(A5),A5; DBF D6. The routines called
 * this way read only A5 and leave D6 and A5 alone. Returns the cycles.
 */
static uint32_t each_object(m68k_t *cpu, uint32_t first, uint32_t stride, uint32_t count,
                            object_fn fn) {
    uint32_t cycles = 8u + 8u + count * (CALL + 8u + 10u) + 4u;
    move_ccr(cpu, 0u);
    uint32_t obj = first;
    for (uint32_t i = 0u; i < count; i++) {
        cpu->a[5] = obj;
        cycles += fn(cpu);
        obj += stride;
    }
    cpu->a[5] = obj;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    return cycles;
}

/*
 * Step 3's large objects: an animation tick, then JSR $01101A, for each.
 * $01101A may change any register when it runs as 68000 code, so the loop
 * takes D6 and A5 back from the CPU after it. Adds to *cycles (the pass's
 * time not yet passed to the bus).
 */
static void animate_large(m68k_t *cpu, uint8_t *ram, uint32_t *total) {
    uint32_t cycles = *total + 8u + 8u + 4u;
    move_ccr(cpu, 0u);
    uint32_t obj = LARGE;
    uint16_t count = 7u;
    for (;;) {
        cpu->a[5] = obj;
        cycles += CALL + sor2_020df4_animate(cpu) + 20u + 8u + 10u; /* BSR, JSR, LEA, DBF */
        if ((nat_ram_r8(ram, obj + 0x32u) & 0x01u) == 0u && !SOR2_FORCE) {
            nat_set_ccr(cpu, nat_ccr(cpu) | NAT_Z); /* BTST: clear */
            cycles += 16u + 8u + 16u;               /* BTST, BNE, RTS */
        } else if (!SOR2_FORCE) {
            cycles += sor2_01101a_place_linked(cpu) + 16u; /* its RTS */
        } else {
            cpu->d[6] = nat_with_w(cpu->d[6], count);
            cpu->a[7] -= 4u; /* the pass's own return address slot */
            nat_call(cpu, CHECK_HELD, &cycles);
            if (cpu->faulted) return;
            cpu->a[7] += 4u;
            count = nat_dw(cpu, 6u);
            obj = cpu->a[5];
        }
        obj += 0x100u;
        if (count-- == 0u) break;
    }
    cpu->a[5] = obj;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    *total = cycles;
}

/*
 * Step 4's sprites, back to front. Adds to *cycles as animate_large; *done
 * is set when the rest of the pass ran as 68000 code.
 */
static void draw_large(m68k_t *cpu, uint8_t *ram, uint32_t *total, bool *done) {
    uint32_t cycles = *total + 8u + 8u;
    uint32_t entry = DRAW_ORDER_END;
    uint16_t count = 13u;
    for (;;) {
        entry -= 2u;
        const uint16_t offset = nat_ram_r16(ram, entry);
        cpu->d[0] = nat_with_w(cpu->d[0], offset);
        move_ccr(cpu, nat_ccr_nz16(offset));
        const uint32_t obj = LARGE + nat_sx16(offset) - 0x24u;
        cpu->a[5] = obj;
        cycles += 10u + 8u + 12u + CALL + sor2_020d0e_build_sprites(cpu) + 12u;
        uint8_t child = nat_ram_r8(ram, obj + 0x1Fu);
        cpu->d[0] = nat_with_b(cpu->d[0], child);
        move_ccr(cpu, nat_ccr_nz8(child));
        if (SOR2_FORCE) {
            const bool positive = child != 0u && (child & 0x80u) == 0u;
            cpu->a[4] = entry;
            cpu->d[6] = nat_with_w(cpu->d[6], count);
            cycles += positive ? 8u : 10u; /* BLE not taken or taken */
            nat_tail(cpu, positive ? FALLBACK : NEXT_LARGE, &cycles);
            *done = true;
            *total = cycles;
            return;
        }
        /*
         * The linked small objects (EXP-0088): while +$1F is positive, the
         * small object it names is drawn and its own +$1F read: BLE not
         * taken, EXT.W D0, LSL.W #5,D0, LEA $FA00.W,A5, LEA 0(A5,D0.W),A5,
         * BSR $020D0E, BRA, MOVE.B $1F(A5),D0. LSL.W of a positive byte
         * shifts out a zero: X and C clear.
         */
        while (child != 0u && (child & 0x80u) == 0u) {
            const uint16_t shifted = (uint16_t)(child << 5);
            cpu->d[0] = nat_with_w(cpu->d[0], shifted);
            nat_set_ccr(cpu, nat_ccr_nz16(shifted));
            const uint32_t small = SMALL + shifted;
            cpu->a[5] = small;
            cycles += 8u + 4u + 16u + 8u + 12u + CALL + sor2_020d0e_build_sprites(cpu) + 10u + 12u;
            child = nat_ram_r8(ram, small + 0x1Fu);
            cpu->d[0] = nat_with_b(cpu->d[0], child);
            move_ccr(cpu, nat_ccr_nz8(child));
        }
        cycles += 10u + 10u; /* BLE, DBF */
        if (count-- == 0u) break;
    }
    cpu->a[4] = entry;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    *total = cycles + 4u; /* the last DBF falls through: 14 */
}

/* Step 5: the small objects whose +$1F is zero. Returns the cycles. */
static uint32_t draw_small(m68k_t *cpu, uint8_t *ram) {
    uint32_t cycles = 8u + 8u + 13u * (12u + 8u + 8u + 10u) + 4u; /* MOVE, BNE, LEA, DBF */
    uint32_t obj = SMALL_REST;
    for (uint32_t i = 0u; i < 13u; i++) {
        const uint8_t child = nat_ram_r8(ram, obj + 0x1Fu);
        cpu->d[0] = nat_with_b(cpu->d[0], child);
        move_ccr(cpu, nat_ccr_nz8(child));
        if (child == 0u) {
            cpu->a[5] = obj;
            cycles += CALL + sor2_020d0e_build_sprites(cpu); /* BNE not taken: 8 */
        } else {
            cycles += 2u; /* BNE taken: 10 */
        }
        obj += 0x20u;
    }
    cpu->a[5] = obj;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    return cycles;
}

uint32_t sor2_020bdc_object_pass(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t sp = cpu->a[7];
    if (ram == 0 || !nat_in_wram(sp) || !nat_in_wram(sp - 8u)) {
        return nat_fault(cpu);
    }
    const uint8_t on = nat_ram_r8(ram, OBJECTS_ON);
    nat_ram_w8(ram, PASS_RUNNING, 0xFFu);
    move_ccr(cpu, nat_ccr_nz8(on));
    if (on == 0u) {
        return 16u + 12u + 12u; /* ST, TST, BNE not taken */
    }
    uint32_t cycles = 16u + 12u + 10u;

    /* Step 1, with the pause byte and the priority word saved on the stack. */
    const uint8_t paused = nat_ram_r8(ram, PAUSED);
    const uint16_t priority = nat_ram_r16(ram, PRIORITY);
    nat_ram_w8(ram, sp - 6u, paused);
    nat_ram_w8(ram, PAUSED, 0u);
    nat_ram_w16(ram, sp - 8u, priority);
    nat_ram_w16(ram, PRIORITY, 0x8000u);
    move_ccr(cpu, NAT_N);
    cycles += 16u + 16u + 8u + 8u + 16u + 16u + 3u * (CALL + CALL + 8u + 10u) + 4u;
    uint32_t obj = SMALL;
    for (uint32_t i = 0u; i < 3u; i++) {
        cpu->a[5] = obj;
        cycles += sor2_020df4_animate(cpu);
        cycles += sor2_020d0e_build_sprites(cpu);
        obj += 0x20u;
    }
    cpu->a[5] = obj;
    cpu->d[6] = nat_with_w(cpu->d[6], 0xFFFFu);
    nat_ram_w16(ram, PRIORITY, priority);
    nat_ram_w8(ram, PAUSED, paused);
    cycles += 16u + 16u;

    /* Step 2 */
    cycles += each_object(cpu, LARGE, 0x100u, 8u, sor2_021e98_effect_sprite);
    cycles += each_object(cpu, MEDIUM, 0x80u, 6u, sor2_021e98_effect_sprite);
    /* Step 3 */
    cycles += each_object(cpu, SMALL_REST, 0x20u, 13u, sor2_020df4_animate);
    animate_large(cpu, ram, &cycles);
    if (cpu->faulted) return 0u;
    cycles += each_object(cpu, MEDIUM, 0x80u, 6u, sor2_020df4_animate);
    /* Step 4 */
    cycles += CALL + sor2_021f6a_sort_draw_order(cpu);
    bool done = false;
    draw_large(cpu, ram, &cycles, &done);
    if (done || cpu->faulted) {
        return cpu->faulted ? 0u : cycles;
    }
    /* Step 5 */
    cycles += draw_small(cpu, ram);
    /* Step 6 */
    cycles += 16u; /* BTST */
    if ((nat_ram_r8(ram, FRAME_COUNT) & 0x01u) == 0u) {
        cycles += 8u + each_object(cpu, LARGE, 0x100u, 8u, sor2_021dd8_marker_sprite);
    } else {
        cycles += 10u + each_object(cpu, MARKERS_BACK, 0xFFFFFF00u, 8u, sor2_021dd8_marker_sprite);
        nat_ram_w8(ram, PASS_RUNNING, 0u);
        cycles += 16u;
    }
    return cpu->faulted ? 0u : cycles;
}
