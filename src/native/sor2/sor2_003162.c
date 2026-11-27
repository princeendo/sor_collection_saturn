/*
 * $003162: the background plane's scroll for the stage section, and the
 * column or row of it that comes into view (task 10, EXP-0050 batch 4).
 * Called once a frame (from $0076A4; also $008968, $00A566).
 *
 * The original jumps through a two-level table (stage $FFFC42, section
 * $FFFC44, from $003178) to a handler per section. On the route every
 * call reached the handler at $003218, the only one written here: the
 * background's Y ($FFFC1E) = the camera's ($FFFC26), its X ($FFFC1A) =
 * twice the camera's ($FFFC22), then the common tail at $0037FC:
 *  - when the background X differs from the last column drawn
 *    ($FFFC80): that is updated, $FFFC46/$FFFC48 = X/Y and $003BE0 draws
 *    a column with the command at $FFFC78 (D5) and the list at $003DF6
 *    for the stage (A0, saved on the stack around the call);
 *  - when the background Y differs from the last row drawn ($FFFC82):
 *    D4 = $F0 (0 when Y is below it, unsigned; never on the route), that
 *    is updated, $FFFC48/$FFFC46 = Y/X, and the routine ends in $003CCA
 *    (a BRA: its RTS returns from this routine).
 * $003BE0 and $003CCA are native and called as C, with the time so far
 * passed to the bus first and the stack as the original has it.
 *
 * Any other handler (none ran on the route), or a table outside the
 * cartridge and work RAM, hands the routine back at entry (nat_decline).
 *
 * Registers left as the original leaves them: D0.W the background Y (or
 * $FFFF after $003CCA), D4.W = $F0, A0 the tail's list (or $003CCA's), and
 * D5 and the callees' registers when they draw.
 *
 * Condition codes: from CMP.W $FFFC82,D0, or the SR $003CCA restores
 * (MOVE.L $FFFC78,D5); X from ADD.W D0,D0.
 *
 * Cycles: the original's per path, callees included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00003162u,
    HANDLERS = 0x00003178u, /* LEA $10(PC,D0.W),A0 at $003166 */
    HANDLER = 0x00003218u,
    TAIL_LISTS = 0x00003DF6u,
    STAGE = 0xFFFFFC42u,
    SECTION = 0xFFFFFC44u,
    CAMERA_X = 0xFFFFFC22u,
    CAMERA_Y = 0xFFFFFC26u,
    BACK_X = 0xFFFFFC1Au,
    BACK_Y = 0xFFFFFC1Eu,
    LAST_COLUMN = 0xFFFFFC80u,
    LAST_ROW = 0xFFFFFC82u,
    DRAW_X = 0xFFFFFC46u,
    DRAW_Y = 0xFFFFFC48u,
    PLANE_COMMAND = 0xFFFFFC78u,
};

/* A0 + the word at A0 + index, the word in the cartridge or work RAM; 0
 * when it is not. */
static uint32_t follow(m68k_t *cpu, uint32_t base, uint16_t index) {
    const uint32_t at = base + nat_sx16(index);
    if ((at & 1u) != 0u || nat_host(cpu, at, 2u) == 0) return 0u;
    return at + nat_sx16(nat_r16(cpu, at));
}

uint32_t sor2_003162_background_scroll(m68k_t *cpu) {
    const uint32_t list = follow(cpu, HANDLERS, nat_r16(cpu, STAGE));
    if (list == 0u || follow(cpu, list, nat_r16(cpu, SECTION)) != HANDLER) {
        return nat_decline(cpu, ENTRY);
    }
    const uint32_t sp = cpu->a[7];
    /* MOVE.W, LEA, ADDA.W, MOVE.W, LEA, ADDA.W, JMP (A0) */
    uint32_t cycles = 12u + 12u + 12u + 12u + 12u + 12u + 8u;

    /* The handler at $003218. */
    const uint16_t back_y = nat_r16(cpu, CAMERA_Y);
    nat_w16(cpu, BACK_Y, back_y);
    const uint16_t camera_x = nat_r16(cpu, CAMERA_X);
    const uint16_t back_x = (uint16_t)(camera_x * 2u);
    nat_w16(cpu, BACK_X, back_x);
    const unsigned x = nat_ccr_add16(camera_x, camera_x) & NAT_X;
    cycles += 20u + 12u + 4u + 12u + 10u; /* MOVE.W, MOVE.W, ADD.W, MOVE.W, BRA.W */

    /* The tail at $0037FC. */
    uint32_t tail = TAIL_LISTS + nat_sx16(nat_r16(cpu, STAGE));
    tail += nat_sx16(nat_r16(cpu, tail));
    cpu->a[0] = tail;
    cycles += 8u + 12u + 12u + 12u + 12u + 12u; /* LEA, MOVE.W, LEA, ADDA.W, MOVE.W, CMP.W */
    if (back_x == nat_r16(cpu, LAST_COLUMN)) {
        cycles += 10u; /* BEQ */
    } else {
        nat_w16(cpu, LAST_COLUMN, back_x);
        nat_w16(cpu, DRAW_X, back_x);
        nat_w32(cpu, sp - 8u, tail); /* MOVE.L A0,-(A7) */
        nat_w16(cpu, DRAW_Y, nat_r16(cpu, BACK_Y));
        cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
        cpu->d[0] = nat_with_w(cpu->d[0], back_x);
        nat_set_ccr(cpu, x | nat_ccr_nz32(cpu->d[5]));
        cpu->a[7] = sp - 8u;
        /* BEQ, MOVE.W, MOVE.W, MOVE.L, MOVE.W, MOVE.L, BSR */
        nat_spend(cpu, cycles + 8u + 12u + 12u + 12u + 20u + 16u + 18u);
        cycles = sor2_003be0_draw_column(cpu) + 16u;
        if (cpu->faulted) return 0u;
        cpu->a[0] = nat_r32(cpu, sp - 8u); /* MOVEA.L (A7)+,A0 */
        cpu->a[7] = sp;
        cycles += 12u;
    }
    cpu->d[4] = nat_with_w(cpu->d[4], 0x00F0u);
    const uint16_t row = nat_r16(cpu, BACK_Y);
    cpu->d[0] = nat_with_w(cpu->d[0], row);
    const uint16_t last_row = nat_r16(cpu, LAST_ROW);
    cycles += 8u + 12u + 12u; /* MOVE.W #$F0, MOVE.W, CMP.W */
    if (row == last_row) {
        nat_set_ccr(cpu, x | nat_ccr_cmp16(row, last_row));
        return cycles + 10u; /* BEQ.W */
    }
    cycles += 12u; /* BEQ.W not taken */
    if (row < last_row) {
        cpu->d[4] = nat_with_w(cpu->d[4], 0u); /* BCC not taken, MOVE.W #0 (never on the route) */
        cycles += 8u + 8u;
    } else {
        cycles += 10u; /* BCC */
    }
    nat_w16(cpu, LAST_ROW, row);
    nat_w16(cpu, DRAW_Y, row);
    nat_w16(cpu, DRAW_X, nat_r16(cpu, BACK_X));
    cpu->d[5] = nat_r32(cpu, PLANE_COMMAND);
    nat_set_ccr(cpu, x | nat_ccr_nz32(cpu->d[5]));
    /* MOVE.W, MOVE.W, MOVE.W, MOVE.L, BRA.W to $003CCA, whose RTS is ours */
    nat_spend(cpu, cycles + 12u + 12u + 20u + 16u + 10u);
    return sor2_003cca_draw_row(cpu);
}
