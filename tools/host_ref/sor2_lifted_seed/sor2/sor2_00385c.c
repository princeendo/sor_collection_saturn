/*
 * $00385C: scroll the camera up or left after the first player, one pixel
 * at most each way, and draw the plane row or column that comes into view
 * (task 10, EXP-0050 batch 4). Called once a frame.
 *
 * The camera ($FFFC22 X, $FFFC26 Y; both count down as it moves) and the
 * stage's limits come from a list at $003996 for stage $FFFC42, row
 * $FFFC44 * 4 (+$0 the left X limit, +$2 a base for the Y test, +$4 the
 * Y limit, low byte of +$6 1 when vertical scrolling is on).
 *
 *  - Up: when vertical scrolling is on and +$2 is nonzero, +$2 - 2 * Y is
 *    at least X, Y is not at the limit, and the first player's +$24 is at
 *    least $80 below Y: Y += 1; when Y differs from the last row drawn
 *    ($FFFC86), that is updated, $FFFC48/$FFFC46 = Y/X and $003CCA draws a
 *    row $F0 pixels down (D4) with the command at $FFFC7C (D5) and the
 *    list at $003DE4 for the stage (A0).
 *  - Left: when X is above the limit and the first player's +$20 is at
 *    least $80 beyond -X: X -= 1; when X differs from the last column
 *    drawn ($FFFC84), that is updated, $FFFC46/$FFFC48 = X/Y and $003BE0
 *    draws a column.
 * $003CCA and $003BE0 are native and called as C, with the time so far
 * passed to the bus first and the stack as the original's BSR leaves it.
 *
 * Never ran on the route, handed back at entry (nat_decline): the first
 * player's +$82 negative (the original then looks at the second player
 * only), or the second player's +$82 not negative (the second player in
 * play: three tests of its +$20/+$24). Nothing in the routine writes those
 * words before it reads them.
 *
 * Registers left as the original leaves them: A1 = $FFFFEF00, A2 =
 * $FFFFF000, A0, D0, D1, D2 by the path taken (and D4, D5 and the
 * callee's registers when it draws).
 *
 * Condition codes: from the last test of the path (CMP.W, CMPI.W) with X
 * from LSL.W, NEG.W or SUBQ.W before it, or the SR $003BE0 restores.
 *
 * Cycles: the original's per path, callees included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000385Cu,
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    LIMITS = 0x00003996u,
    DRAW_LISTS = 0x00003DE4u,
    STAGE = 0xFFFFFC42u,
    SECTION = 0xFFFFFC44u,
    CAMERA_X = 0xFFFFFC22u,
    CAMERA_Y = 0xFFFFFC26u,
    LAST_COLUMN = 0xFFFFFC84u,
    LAST_ROW = 0xFFFFFC86u,
    DRAW_X = 0xFFFFFC46u,
    DRAW_Y = 0xFFFFFC48u,
    PLANE_COMMAND = 0xFFFFFC7Cu,
};

/* LSL.W #2: N Z of the result, C and X the last bit out (bit 14). */
static unsigned ccr_lsl2(uint16_t v) {
    const unsigned out = (v & 0x4000u) != 0u ? (NAT_C | NAT_X) : 0u;
    return nat_ccr_nz16((uint16_t)(v << 2)) | out;
}

/* The stage's list: A0 = table + table[stage] (LEA, MOVE.W, LEA, ADDA.W). */
static uint32_t stage_list(m68k_t *cpu, uint32_t table) {
    const uint32_t at = table + nat_sx16(nat_r16(cpu, STAGE));
    return at + nat_sx16(nat_r16(cpu, at));
}

uint32_t sor2_00385c_scroll_camera(m68k_t *cpu) {
    if ((int16_t)nat_r16(cpu, PLAYER1 + 0x82u) < 0 || (int16_t)nat_r16(cpu, PLAYER2 + 0x82u) >= 0) {
        return nat_decline(cpu, ENTRY);
    }
    const uint32_t sp = cpu->a[7];
    uint32_t d0 = cpu->d[0];
    uint32_t d1 = cpu->d[1];
    uint32_t d2 = cpu->d[2];
    unsigned x = nat_ccr(cpu) & NAT_X;
    cpu->a[1] = PLAYER1;
    cpu->a[2] = PLAYER2;
    uint32_t cycles = 8u + 8u + 12u + 10u; /* LEA, LEA, TST.W, BPL taken */

    /* Up. */
    uint32_t list = stage_list(cpu, LIMITS);
    uint16_t row = (uint16_t)(nat_r16(cpu, SECTION) << 2);
    d0 = nat_with_w(d0, row);
    d1 = nat_with_w(d1, nat_r16(cpu, list + nat_sx16(row) + 6u));
    d1 = nat_with_b(d1, (uint8_t)((uint8_t)d1 - 1u)); /* SUBQ.B #1 */
    x = (uint8_t)d1 == 0xFFu ? NAT_X : 0u;
    cycles += 8u + 12u + 12u + 12u + 12u + 10u + 14u + 4u;
    bool draw_row = false;
    if ((uint8_t)d1 != 0u) {
        cycles += 12u + 10u; /* BEQ.W not taken, BRA.W */
    } else {
        const uint16_t base = nat_r16(cpu, list + nat_sx16(row) + 2u);
        d0 = nat_with_w(d0, base);
        cycles += 10u + 14u;
        if (base == 0u) {
            cycles += 10u;
        } else {
            const uint16_t y = nat_r16(cpu, CAMERA_Y);
            d1 = nat_with_w(d1, (uint16_t)(y * 2u));
            const uint16_t reach = (uint16_t)(base - (uint16_t)(y * 2u));
            d0 = nat_with_w(d0, reach);
            x = nat_ccr_sub16(base, (uint16_t)(y * 2u)) & NAT_X;
            cycles += 8u + 12u + 4u + 4u + 12u;
            if ((int16_t)reach < (int16_t)nat_r16(cpu, CAMERA_X)) {
                cycles += 10u; /* BLT */
            } else {
                row = (uint16_t)(nat_r16(cpu, SECTION) << 2);
                x = ccr_lsl2(nat_r16(cpu, SECTION)) & NAT_X;
                d0 = nat_with_w(d0, row);
                const uint16_t limit = nat_r16(cpu, list + nat_sx16(row) + 4u);
                d1 = nat_with_w(d1, limit);
                cycles += 8u + 12u + 10u + 14u + 12u;
                if (limit == y) {
                    cycles += 10u;
                } else {
                    d0 = nat_with_w(d0, y);
                    const uint16_t gap = (uint16_t)(nat_r16(cpu, PLAYER1 + 0x24u) - y);
                    d1 = nat_with_w(d1, gap);
                    x = nat_ccr_sub16(nat_r16(cpu, PLAYER1 + 0x24u), y) & NAT_X;
                    /* BEQ, MOVE.W, TST.W, BMI, MOVE.W, SUB.W, CMPI.W */
                    cycles += 8u + 12u + 12u + 8u + 12u + 4u + 8u;
                    if ((int16_t)gap < 0x80) {
                        cycles += 10u;
                    } else {
                        cycles += 8u + 12u + 10u; /* BLT, TST.W $82(A2), BMI taken */
                        const uint16_t new_y = (uint16_t)(y + 1u);
                        nat_w16(cpu, CAMERA_Y, new_y);
                        x = nat_ccr_add16(y, 1u) & NAT_X;
                        d0 = nat_with_w(d0, new_y);
                        cycles += 16u + 12u + 12u;
                        if (new_y == nat_r16(cpu, LAST_ROW)) {
                            cycles += 10u;
                        } else {
                            nat_w16(cpu, LAST_ROW, new_y);
                            nat_w16(cpu, DRAW_Y, new_y);
                            nat_w16(cpu, DRAW_X, nat_r16(cpu, CAMERA_X));
                            d0 = nat_with_w(d0, nat_r16(cpu, STAGE));
                            cpu->a[0] = stage_list(cpu, DRAW_LISTS);
                            cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
                            cpu->d[4] = nat_with_w(cpu->d[4], 0xF0u);
                            /* BEQ, MOVE.W x2, MOVE.W mem, LEA, MOVE.W, LEA, ADDA.W, MOVE.L, MOVE.W, BSR */
                            cycles += 8u + 12u + 12u + 20u + 8u + 12u + 12u + 12u + 16u + 8u + 18u;
                            draw_row = true;
                        }
                    }
                }
            }
        }
    }
    if (draw_row) {
        cpu->d[0] = d0;
        cpu->d[1] = d1;
        cpu->d[2] = d2;
        nat_set_ccr(cpu, x); /* MOVE.W #$F0,D4: N Z V C clear */
        cpu->a[7] = sp - 4u; /* the original's A7; its BSR pushes below */
        nat_spend(cpu, cycles);
        cycles = sor2_003cca_draw_row(cpu) + 16u;
        if (cpu->faulted) return 0u;
        cpu->a[7] = sp;
        d0 = cpu->d[0];
        d1 = cpu->d[1];
        d2 = cpu->d[2];
    }

    /* Left ($003916). */
    cpu->a[1] = PLAYER1;
    cpu->a[2] = PLAYER2;
    list = stage_list(cpu, LIMITS);
    cpu->a[0] = list;
    const uint16_t section = nat_r16(cpu, SECTION);
    row = (uint16_t)(section << 2);
    d2 = nat_with_w(d2, row);
    x = ccr_lsl2(section) & NAT_X;
    const uint16_t cam_x = nat_r16(cpu, CAMERA_X);
    d0 = nat_with_w(d0, cam_x);
    const uint16_t left_limit = nat_r16(cpu, list + nat_sx16(row));
    unsigned ccr = x | nat_ccr_cmp16(cam_x, left_limit);
    /* LEA x3, MOVE.W, LEA, ADDA.W, MOVE.W, LSL #2, MOVE.W, CMP.W */
    cycles += 8u + 8u + 8u + 12u + 12u + 12u + 12u + 10u + 12u + 14u;
    bool draw_column = false;
    if ((int16_t)cam_x <= (int16_t)left_limit) {
        cycles += 10u; /* BLE */
    } else {
        const uint16_t neg_x = (uint16_t)(0u - cam_x);
        d0 = nat_with_w(d0, neg_x);
        x = nat_ccr_sub16(0u, cam_x) & NAT_X;
        const uint16_t px = nat_r16(cpu, PLAYER1 + 0x20u);
        const uint16_t gap = (uint16_t)(px - neg_x);
        d1 = nat_with_w(d1, gap);
        x = nat_ccr_sub16(px, neg_x) & NAT_X;
        ccr = x | nat_ccr_cmp16(gap, 0x80u);
        /* BLE, NEG, TST.W, BMI, MOVE.W, SUB.W, CMPI.W */
        cycles += 8u + 4u + 12u + 8u + 12u + 4u + 8u;
        if ((int16_t)gap < 0x80) {
            cycles += 10u;
        } else {
            cycles += 8u + 12u + 10u; /* BLT, TST.W $82(A2), BMI taken */
            const uint16_t new_x = (uint16_t)(cam_x - 1u);
            nat_w16(cpu, CAMERA_X, new_x);
            x = nat_ccr_sub16(cam_x, 1u) & NAT_X;
            cpu->a[0] = stage_list(cpu, DRAW_LISTS);
            d0 = nat_with_w(d0, new_x);
            const uint16_t last = nat_r16(cpu, LAST_COLUMN);
            ccr = x | nat_ccr_cmp16(new_x, last);
            d0 = nat_with_w(d0, new_x);
            /* SUBQ.W, LEA, MOVE.W, LEA, ADDA.W, MOVE.W, CMP.W */
            cycles += 16u + 8u + 12u + 12u + 12u + 12u + 12u;
            if (new_x == last) {
                cycles += 10u;
            } else {
                nat_w16(cpu, LAST_COLUMN, new_x);
                nat_w16(cpu, DRAW_X, new_x);
                nat_w16(cpu, DRAW_Y, nat_r16(cpu, CAMERA_Y));
                cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
                ccr = x | nat_ccr_nz32(cpu->d[5]);
                cycles += 8u + 12u + 12u + 20u + 16u + 18u; /* BEQ, MOVE.W x2, MOVE.W, MOVE.L, BSR */
                draw_column = true;
            }
        }
    }
    cpu->d[0] = d0;
    cpu->d[1] = d1;
    cpu->d[2] = d2;
    nat_set_ccr(cpu, ccr);
    if (draw_column) {
        cpu->a[7] = sp - 4u;
        nat_spend(cpu, cycles);
        cycles = sor2_003be0_draw_column(cpu) + 16u;
        if (cpu->faulted) return 0u;
        cpu->a[7] = sp;
    }
    return cycles;
}
