/*
 * $00B4CC: one player's frame (task 12, EXP-0051). Called twice a frame
 * from the main loop ($007676, $00768A) with A2 the player ($FFEF00, then
 * $FFF000), A1 the other player and D7.W the player's buttons ($FFFC6E,
 * $FFFC70).
 *
 * The original:
 *  - when the byte $FFFCC9 is nonzero clears D7.W (run here since
 *    EXP-0092); when the player's +$82
 *    is not negative and button bit 7 is pressed it requests a sound
 *    ($040008, D0 = D1 = 0) after setting $FFFC3F (never on the route);
 *  - counts the word +$50 down when it is nonzero;
 *  - selects the player's state handler: the set +$0C & $FE indexes the
 *    word offsets at $00B4C4 (A0 = $B4C4 + set + the word there), the
 *    state +$00 & $FE the word offsets at A0 - 2 + state; JSR to it. On
 *    the route the handlers are the twelve in HANDLERS below: $00B558 (the
 *    second player's start prompt, a native routine, called as C) and
 *    the 68000 handlers (twenty-one since EXP-0092), run inside this call
 *    (nat_jsr; EXP-0092: none can reach a frame wait, see HANDLERS;
 *    before, a 68000 handler handed the rest off at its JSR at $00B516);
 *  - $001B3C, the score redraw test (native, called as C);
 *  - then (BRA $00D6C8) keeps the player inside the area: the X limits are
 *    the camera $FFFC22 + $10 and + $130, narrowed by the section's record
 *    (the table at $00D890, by stage $FFFC42 and section $FFFC44 * 8:
 *    bit 1 of its flags word +$0C, a sloped edge between +$08 and +$0A;
 *    bit 0, a left wall at +$04 with bit 2, else a sloped left edge
 *    between +$04 and +$06, run here since EXP-0092).
 *    X (+$20 + the X speed +$40) is clamped to them, stored, +$02 = X +
 *    the X offset +$5A, the X speed cleared, $004B18 (native, as C) with
 *    the old X and the words D3.W, D6.W on the stack (MOVEM.W; restored
 *    sign-extended). When the X was clamped and bit 5 of +$49 is set
 *    (holding someone), the held object's X (+$20 of the object at +$86)
 *    follows from the table at $005692. Then Y (+$24 + the Y speed +$44)
 *    is limited to $FFFC26 + $D8, stored, +$06 = Y + +$5E, the Y speed
 *    cleared and $004B18 again with the old Y on the stack.
 *
 * Hand-overs (paths that never ran on the route):
 *  - at entry, before anything changes (nat_decline): +$82
 *    not negative with button bit 7; state 0 (no handler); a handler not
 *    in HANDLERS; $00B558 when it would hand itself back ($FFFC6D, button
 *    bit 7);
 *  - later, the rest as 68000 code from the instruction whose branch would
 *    go the never-ran way, registers and stack as the original has them
 *    there (nat_rest: handed off, or inside the call from C): $00D7A4 and $00D87C when
 *    $004B18 returns C set, $00D7DA when the two players' facing differs
 *    in the hold path, $00D81E when the Y speed is negative.
 *  With SOR2_FORCE (replay check) the routine resumes at one of $00D6C8,
 *  $00D7A4, $00D7DA (when reached), $00D81E or $00D87C, chosen by the
 *  frame counter $FFFC11.
 *
 * Stack: the original's below its return address slot (A7 - 4 at the
 * hook): the old X at A7 - 8, D3.W at A7 - 12 and D6.W at A7 - 10 during
 * the first $004B18, the old Y at A7 - 8 during the second.
 *
 * Registers left as the original leaves them: D0 = the old Y (popped),
 * D1.W the section record's first word, D2.W the Y limit, D5.B the X
 * clamp flag, D7.W the section * 8, A0 the stage's section records; D3
 * (its word restored sign-extended, then the second $004B18), D6, D4,
 * A1, A3 as the paths and callees leave them.
 *
 * Condition codes: from MOVE.L (A7)+,D0 (N Z, V C clear), X as the second
 * $004B18 leaves it.
 *
 * Cycles: the original's instruction times summed per path, callees
 * included (a 68000 handler's time passes as it runs).
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000B4CCu,
    NO_BUTTONS = 0xFFFFFCC9u,
    SET_TABLE = 0x0000B4C4u,
    PROMPT = 0x0000B558u,
    PROMPT_OTHER_MODE = 0xFFFFFC6Du,
    CAMERA_X = 0xFFFFFC22u,
    CAMERA_Y = 0xFFFFFC26u,
    STAGE = 0xFFFFFC42u,
    SECTION = 0xFFFFFC44u,
    FRAME = 0xFFFFFC11u,
    AREAS = 0x0000D890u,
    HOLD_OFFSETS = 0x00005692u,
    AT_AREA = 0x0000D6C8u,
    AFTER_X_TOUCH = 0x0000D7A4u,
    HOLD_FACING = 0x0000D7DAu,
    Y_SPEED_TEST = 0x0000D81Eu,
    AFTER_Y_TOUCH = 0x0000D87Cu,
};

/*
 * The state handlers run here; others are handed back. The first twelve ran
 * on EXP-0051's route; EXP-0092 adds the rest of the four characters' state
 * tables (sets 0-6, from $00ACC0), seen on the whole-game routes. Each is
 * checked by tools/host_ref/m68k/frame_wait_reach.py to reach no frame wait; the one
 * indirect jump on their paths, the JSR (A0) at $0049FA (object types $8C
 * to $94 through the five word offsets at $004A0E), was resolved by hand
 * and its targets checked the same way.
 */
static const uint32_t HANDLERS[] = {
    0x00B558u, 0x00BB62u, 0x00BBA0u, 0x00BC80u, 0x00BD06u, 0x00C25Eu,
    0x00C2B6u, 0x00C468u, 0x00C58Eu, 0x00C9B4u, 0x00CA26u, 0x00CC48u,
    0x00C0F2u, 0x00C5E6u, 0x00C750u, 0x00C77Cu, 0x00C86Cu, 0x00C900u,
    0x00CDB2u, 0x00CF68u, 0x00D132u, 0x00D356u,
};

/* The handler for the player's set and state (0: state 0, no handler). */
static uint32_t handler_of(m68k_t *cpu, uint32_t player) {
    const uint16_t set = (uint16_t)(nat_r16(cpu, player + 0x0Cu) & 0xFEu);
    uint32_t table = SET_TABLE + set;
    table += nat_sx16(nat_r16(cpu, table));
    const uint16_t state = (uint16_t)(nat_r16(cpu, player) & 0xFEu);
    if (state == 0u) return 0u;
    const uint32_t at = table + state - 2u;
    return (at + nat_sx16(nat_r16(cpu, at))) & NAT_ADDR_MASK;
}

static bool known_handler(uint32_t handler) {
    for (unsigned i = 0u; i < sizeof HANDLERS / sizeof HANDLERS[0]; i++) {
        if (HANDLERS[i] == handler) return true;
    }
    return false;
}

/* The section's record (A0) and its offset D7.W, as at $00D6E6-$00D6F8. */
static uint32_t area_record(m68k_t *cpu, uint16_t *row) {
    uint32_t a0 = AREAS + nat_sx16(nat_r16(cpu, STAGE));
    a0 += nat_sx16(nat_r16(cpu, a0));
    *row = (uint16_t)(nat_r16(cpu, SECTION) << 3);
    return a0;
}

/* SOR2_FORCE: which hand-over to take this call (0-4). */
static unsigned forced_point(m68k_t *cpu) {
    return SOR2_FORCE ? (unsigned)nat_r8(cpu, FRAME) % 5u : 5u;
}

/*
 * The rest as 68000 code from `pc`, A7 there `a7`, CCR `ccr`: handed off
 * when `top` (called from the hook or translated code, EXP-0060), else
 * inside the call.
 */
static uint32_t rest_from(m68k_t *cpu, bool top, uint32_t pc, uint32_t sp, uint32_t a7, unsigned ccr,
                          uint32_t cycles) {
    cpu->a[7] = a7;
    nat_set_ccr(cpu, ccr);
    cycles = nat_rest(cpu, top, pc, sp, cycles);
    return cpu->faulted ? 0u : cycles;
}

static uint32_t add32_x(uint32_t a, uint32_t b) {
    return (uint32_t)(a + b) < a ? NAT_X : 0u;
}

uint32_t sor2_00b4cc_player(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const bool top = nat_top_level(cpu, ENTRY) && !SOR2_FORCE;
    const uint32_t player = cpu->a[2];
    const uint32_t handler = handler_of(cpu, player);
    /* $FFFCC9 set: CLR.W D7, no buttons this frame (EXP-0092). */
    const bool no_buttons = nat_r8(cpu, NO_BUTTONS) != 0u;
    const uint32_t buttons = no_buttons ? 0u : (cpu->d[7] & 0xFFFFu);
    if (((int16_t)nat_r16(cpu, player + 0x82u) >= 0 && (buttons & 0x80u) != 0u) || handler == 0u ||
        !known_handler(handler) ||
        (handler == PROMPT && (nat_r8(cpu, PROMPT_OTHER_MODE) != 0u || (buttons & 0x80u) != 0u))) {
        return nat_decline(cpu, ENTRY);
    }
    const unsigned force = forced_point(cpu);

    /* TST.B, BEQ (or BEQ not taken and CLR.W D7); TST.W +$82, BMI or
     * BTST #7,D7, BEQ; TST.W +$50, BEQ */
    uint32_t cycles = 12u + 10u + 12u;
    if (no_buttons) {
        cpu->d[7] = nat_with_w(cpu->d[7], 0u);
        cycles += 8u + 4u - 10u;
    }
    if ((int16_t)nat_r16(cpu, player + 0x82u) < 0) {
        cycles += 10u;
    } else {
        cycles += 8u + 10u + 10u;
    }
    unsigned x = nat_ccr(cpu) & NAT_X;
    const uint16_t delay = nat_r16(cpu, player + 0x50u);
    cycles += 12u;
    if (delay != 0u) {
        nat_w16(cpu, player + 0x50u, (uint16_t)(delay - 1u));
        x = nat_ccr_sub16(delay, 1u) & NAT_X;
        cycles += 8u + 16u;
    } else {
        cycles += 10u;
    }
    /* MOVE.W, ANDI.W, LEA, ADDA.W; MOVE.W, ANDI.W, BEQ; LEA, ADDA.W, JSR (A0) */
    const uint16_t state = (uint16_t)(nat_r16(cpu, player) & 0xFEu);
    cpu->d[0] = nat_with_w(cpu->d[0], state);
    cpu->a[0] = handler;
    nat_set_ccr(cpu, x | nat_ccr_nz16(state));
    cycles += 12u + 8u + 12u + 12u + 12u + 8u + 8u + 12u + 12u;
    cpu->a[7] = sp - 4u; /* our return address slot */
    /*
     * EXP-0092: no handler in HANDLERS can reach a frame wait (every static
     * path followed by tools/host_ref/m68k/frame_wait_reach.py: none reaches $001A18
     * or $001A5E, none jumps indirectly), so each runs inside this call,
     * translated where it can be, and the area limits below run as C. Until
     * then a 68000 handler handed the rest off at its JSR (EXP-0060), so the
     * area limits always ran as translated code.
     */
    cycles += 16u; /* JSR (A0) */
    nat_jsr(cpu, handler, &cycles);
    if (cpu->faulted) return 0u;

    /* JSR $001B3C (native, as C) */
    nat_spend(cpu, cycles + 20u);
    cycles = sor2_001b3c_score_check(cpu) + 16u;
    if (cpu->faulted) return 0u;
    cycles += 10u; /* BRA $00D6C8 */

    /* $00D6C8: the X limits */
    if (force == 0u) {
        return rest_from(cpu, top, AT_AREA, sp, sp - 4u, nat_ccr(cpu), cycles);
    }
    uint8_t clamped_y = 0u; /* D3.B */
    uint8_t clamped = 0u;   /* D5.B */
    const uint16_t camera_x = nat_r16(cpu, CAMERA_X);
    const uint16_t left = (uint16_t)(0u - camera_x + 0x10u);
    const uint16_t right = (uint16_t)(0u - camera_x + 0x130u);
    uint32_t x_pos = nat_r32(cpu, player + 0x20u) + nat_r32(cpu, player + 0x40u);
    x_pos = (x_pos >> 16) | (x_pos << 16);
    uint16_t row;
    const uint32_t areas = area_record(cpu, &row);
    cpu->a[0] = areas;
    cpu->d[7] = nat_with_w(cpu->d[7], row);
    const uint32_t rec = areas + nat_sx16(row);
    const uint16_t flags = nat_r16(cpu, rec + 0x0Cu);
    cpu->d[6] = nat_with_w(cpu->d[6], flags);
    /* SF, SF, MOVE.W, NEG.W, MOVE.W, ADDI.W, ADDI.W, MOVE.L, ADD.L, SWAP,
       LEA, MOVE.W, LEA, ADDA.W, MOVE.W, LSL.W, MOVE.W, BTST, BEQ */
    cycles += 4u + 4u + 12u + 4u + 4u + 8u + 8u + 16u + 18u + 4u + 8u + 12u + 12u + 12u + 12u + 12u + 14u +
              10u + 10u;
    uint16_t xw = (uint16_t)x_pos;
    /*
     * $00D704 (EXP-0092): flags bit 0 adds a left edge before the camera's.
     * Bit 2 set: a wall at +$04; else, between +$04 and +$06, a slope
     * mirroring the right edge of bit 1. Either sets D3.B; the slope D5.B
     * too. Then the camera's left limit is skipped.
     */
    bool left_done = false;
    if ((flags & 1u) != 0u) {
        cycles -= 2u; /* BEQ not taken: 8 */
        const int16_t edge_from = (int16_t)nat_r16(cpu, rec + 4u);
        cycles += 10u; /* BTST #2,D6 */
        if ((flags & 4u) != 0u) {
            cycles += 8u + 14u; /* BEQ not taken, CMP.W 4(A0,D7.W),D0 */
            if ((int16_t)xw >= edge_from) {
                cycles += 10u; /* BGE */
            } else {
                xw = (uint16_t)edge_from;
                clamped_y = 0xFFu;
                cycles += 8u + 14u + 6u + 10u; /* BGE not taken, MOVE.W, ST D3, BRA */
                left_done = true;
            }
        } else {
            cycles += 10u + 14u; /* BEQ taken, CMP.W 4(A0,D7.W),D0 */
            if ((int16_t)xw < edge_from) {
                cycles += 10u; /* BLT */
            } else {
                const int16_t edge_to = (int16_t)nat_r16(cpu, rec + 6u);
                cycles += 8u + 14u; /* BLT not taken, CMP.W 6(A0,D7.W),D0 */
                if ((int16_t)xw >= edge_to) {
                    cycles += 10u; /* BGE */
                } else {
                    uint16_t d4 = (uint16_t)(nat_r16(cpu, player + 0x24u) - nat_r16(cpu, rec));
                    d4 = (uint16_t)(0u - (uint16_t)(d4 * 2u));
                    d4 = (uint16_t)(d4 + (uint16_t)edge_to);
                    cpu->d[4] = nat_with_w(cpu->d[4], d4);
                    /* BGE not taken, MOVE.W, SUB.W, ADD.W, NEG.W, ADD.W, CMP.W D2,D4 */
                    cycles += 8u + 12u + 14u + 4u + 4u + 14u + 4u;
                    if ((int16_t)d4 >= (int16_t)right) {
                        cycles += 10u; /* BGE */
                    } else {
                        cycles += 8u + 4u; /* BGE not taken, CMP.W D4,D0 */
                        if ((int16_t)xw > (int16_t)d4) {
                            cycles += 10u; /* BGT */
                        } else {
                            xw = d4;
                            clamped_y = 0xFFu;
                            clamped = 0xFFu;
                            cycles += 8u + 4u + 6u + 6u + 10u; /* MOVE.W, ST D3, ST D5, BRA */
                            left_done = true;
                        }
                    }
                }
            }
        }
    }
    if (!left_done) {
        cycles += 4u; /* CMP.W D1,D0 */
        if ((int16_t)xw > (int16_t)left) {
            cycles += 10u;
        } else {
            xw = left;
            clamped = 0xFFu;
            cycles += 8u + 4u + 6u;
        }
    }
    cycles += 10u; /* BTST #1,D6 */
    bool edge_done = false;
    if ((flags & 2u) == 0u) {
        cycles += 10u;
    } else {
        cycles += 8u + 14u;
        const int16_t edge_from = (int16_t)nat_r16(cpu, rec + 8u);
        const int16_t edge_to = (int16_t)nat_r16(cpu, rec + 0x0Au);
        if ((int16_t)xw < edge_from) {
            cycles += 10u;
        } else {
            cycles += 8u + 14u;
            if ((int16_t)xw >= edge_to) {
                cycles += 10u;
            } else {
                cycles += 8u;
                uint16_t d4 = (uint16_t)(nat_r16(cpu, player + 0x24u) - nat_r16(cpu, rec));
                d4 = (uint16_t)(d4 * 2u);
                d4 = (uint16_t)(d4 + (uint16_t)edge_from);
                cpu->d[4] = nat_with_w(cpu->d[4], d4);
                cycles += 12u + 14u + 4u + 14u + 4u; /* MOVE, SUB, ADD, ADD, CMP D2,D4 */
                if ((int16_t)d4 >= (int16_t)right) {
                    cycles += 10u;
                } else {
                    cycles += 8u + 4u; /* BGE not taken, CMP D4,D0 */
                    edge_done = true;
                    if ((int16_t)xw < (int16_t)d4) {
                        cycles += 10u;
                    } else {
                        xw = d4;
                        clamped_y = 0xFFu;
                        clamped = 0xFFu;
                        cycles += 8u + 4u + 6u + 6u + 10u;
                    }
                }
            }
        }
    }
    if (!edge_done) {
        cycles += 4u; /* CMP.W D2,D0 */
        if ((int16_t)xw < (int16_t)right) {
            cycles += 10u;
        } else {
            xw = right;
            clamped = 0xFFu;
            cycles += 8u + 4u + 6u;
        }
    }
    cpu->d[1] = nat_with_w(cpu->d[1], left);
    cpu->d[2] = nat_with_w(cpu->d[2], right);
    cpu->d[3] = nat_with_b(cpu->d[3], clamped_y);
    cpu->d[5] = nat_with_b(cpu->d[5], clamped);
    x_pos = (x_pos & 0xFFFF0000u) | xw;
    x_pos = (x_pos >> 16) | (x_pos << 16); /* SWAP */
    cpu->d[0] = x_pos;

    /* MOVE.L +$20,-(A7); MOVEM.W D3/D6,-(A7); store X, +$02, clear speed */
    nat_w32(cpu, sp - 8u, nat_r32(cpu, player + 0x20u));
    nat_w16(cpu, sp - 12u, (uint16_t)cpu->d[3]);
    nat_w16(cpu, sp - 10u, (uint16_t)cpu->d[6]);
    nat_w32(cpu, player + 0x20u, x_pos);
    const uint32_t x_offset = nat_r32(cpu, player + 0x5Au);
    const uint32_t shown_x = x_pos + x_offset;
    x = add32_x(x_pos, x_offset);
    cpu->d[0] = shown_x;
    nat_w32(cpu, player + 0x02u, shown_x);
    nat_w32(cpu, player + 0x40u, 0u);
    cycles += 4u + 24u + 16u + 16u + 18u + 16u + 24u + 20u; /* SWAP .. JSR */
    cpu->a[7] = sp - 12u;
    nat_set_ccr(cpu, x | NAT_Z);
    nat_spend(cpu, cycles);
    cycles = sor2_004b18_find_touching(cpu) + 16u;
    if (cpu->faulted) return 0u;
    if ((nat_ccr(cpu) & NAT_C) != 0u || force == 1u) {
        return rest_from(cpu, top, AFTER_X_TOUCH, sp, sp - 12u, nat_ccr(cpu), cycles);
    }
    x = nat_ccr(cpu) & NAT_X;
    cycles += 10u; /* BCC */
    /* MOVEM.W (A7)+,D3/D6; MOVE.L (A7)+,D0; TST.B D5; BEQ */
    cpu->d[3] = nat_sx16(nat_r16(cpu, sp - 12u));
    cpu->d[6] = nat_sx16(nat_r16(cpu, sp - 10u));
    cpu->d[0] = nat_r32(cpu, sp - 8u);
    cpu->a[7] = sp - 4u;
    cycles += 20u + 12u + 4u;
    if ((uint8_t)cpu->d[5] == 0u) {
        cycles += 10u;
    } else {
        cycles += 8u + 16u; /* BTST #5,+$49 */
        if ((nat_r8(cpu, player + 0x49u) & 0x20u) == 0u) {
            cycles += 10u;
        } else {
            /* MOVEA.L, MOVE.W, MOVE.W, EOR.W, BTST, BNE */
            const uint32_t held = nat_r32(cpu, player + 0x86u);
            cpu->a[3] = held;
            const uint16_t facing = (uint16_t)(nat_r16(cpu, player + 0x0Eu) ^ nat_r16(cpu, held + 0x0Eu));
            cpu->d[1] = nat_with_w(cpu->d[1], nat_r16(cpu, held + 0x0Eu));
            cpu->d[0] = nat_with_w(cpu->d[0], facing);
            cycles += 8u + 16u + 12u + 12u + 4u + 10u;
            const unsigned ccr = x | (nat_ccr_nz16(facing) & ~NAT_Z) | ((facing & 1u) == 0u ? NAT_Z : 0u);
            if ((facing & 1u) != 0u || force == 2u) {
                return rest_from(cpu, top, HOLD_FACING, sp, sp - 4u, ccr, cycles);
            }
            cpu->a[1] = HOLD_OFFSETS;
            cycles += 8u + 12u + 10u; /* BNE, MOVEA.L, BRA */
            const uint16_t px = nat_r16(cpu, player + 0x20u);
            const uint16_t face = nat_r16(cpu, player + 0x0Eu);
            const uint16_t set = nat_r16(cpu, player + 0x0Cu);
            const uint16_t index = (uint16_t)((uint16_t)((face & 1u) + set) * 2u);
            const uint16_t offset = nat_r16(cpu, HOLD_OFFSETS + nat_sx16(index));
            const uint16_t hx = (uint16_t)(px - offset);
            x = nat_ccr_sub16(px, offset) & NAT_X;
            cpu->d[0] = nat_with_w(cpu->d[0], index);
            cpu->d[2] = nat_with_w(cpu->d[2], hx);
            nat_w16(cpu, held + 0x20u, hx);
            cycles += 12u + 12u + 8u + 12u + 4u + 14u + 12u;
        }
    }

    /* $00D804: the Y limit */
    const uint16_t bottom = (uint16_t)(nat_r16(cpu, CAMERA_Y) + 0xD8u);
    cpu->d[1] = nat_with_w(cpu->d[1], nat_r16(cpu, cpu->a[0] + nat_sx16(nat_dw(cpu, 7u))));
    cpu->d[2] = nat_with_w(cpu->d[2], bottom);
    const uint32_t old_y = nat_r32(cpu, player + 0x24u);
    const uint32_t y_speed = nat_r32(cpu, player + 0x44u);
    uint32_t y_pos = old_y + y_speed;
    x = add32_x(old_y, y_speed);
    y_pos = (y_pos >> 16) | (y_pos << 16);
    cpu->d[0] = y_pos;
    cycles += 12u + 14u + 8u + 16u + 18u + 4u + 12u + 8u; /* .. TST.W, BMI */
    if ((int16_t)(y_speed >> 16) < 0 || force == 3u) {
        return rest_from(cpu, top, Y_SPEED_TEST, sp, sp - 4u, x | nat_ccr_nz16((uint16_t)(y_speed >> 16)), cycles - 8u);
    }
    uint16_t yw = (uint16_t)y_pos;
    cycles += 4u; /* CMP.W D2,D0 */
    if ((int16_t)yw < (int16_t)bottom) {
        cycles += 10u;
    } else {
        yw = bottom;
        cycles += 8u + 4u + 10u;
    }
    y_pos = (y_pos & 0xFFFF0000u) | yw;
    y_pos = (y_pos >> 16) | (y_pos << 16); /* SWAP */
    /* MOVE.L +$24,-(A7); store Y, +$06, clear speed; JSR $004B18 */
    nat_w32(cpu, sp - 8u, old_y);
    nat_w32(cpu, player + 0x24u, y_pos);
    const uint32_t y_offset = nat_r32(cpu, player + 0x5Eu);
    const uint32_t shown_y = y_pos + y_offset;
    x = add32_x(y_pos, y_offset);
    cpu->d[0] = shown_y;
    nat_w32(cpu, player + 0x06u, shown_y);
    nat_w32(cpu, player + 0x44u, 0u);
    cycles += 4u + 24u + 16u + 18u + 16u + 24u + 20u;
    cpu->a[7] = sp - 8u;
    nat_set_ccr(cpu, x | NAT_Z);
    nat_spend(cpu, cycles);
    cycles = sor2_004b18_find_touching(cpu) + 16u;
    if (cpu->faulted) return 0u;
    if ((nat_ccr(cpu) & NAT_C) != 0u || force == 4u) {
        return rest_from(cpu, top, AFTER_Y_TOUCH, sp, sp - 8u, nat_ccr(cpu), cycles);
    }
    cycles += 10u + 12u; /* BCC, MOVE.L (A7)+,D0 */
    cpu->d[0] = nat_r32(cpu, sp - 8u);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz32(cpu->d[0]));
    cpu->a[7] = sp;
    return cycles;
}
