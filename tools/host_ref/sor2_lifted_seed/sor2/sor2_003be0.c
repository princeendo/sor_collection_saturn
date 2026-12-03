/*
 * $003BE0: write one column of 32 cells of a scroll plane to the VDP
 * (task 10, EXP-0050 batch 4). Called from $003828 and $003990 when the
 * camera crosses an 8-pixel column.
 *
 * Inputs: A0 the stage's map header list, D5 the VDP write command of the
 * plane's first cell; work RAM $FFFC44 (section), $FFFC2C (map width in
 * blocks), $FFFC46 (camera X), $FFFC48 (camera Y).
 *
 * With interrupts masked (the SR saved on the stack and restored at the
 * end), it finds the map row for the section (A0 += the word at
 * A0 + $FC44), the block under the new column (two block numbers, bits 0-5
 * of the bytes at the block and one map row below it), and from the long
 * table at $004092 each block's cell data (A5 for the upper, A6 for the
 * lower block), offset to the column and row. It sets the VDP's increment
 * to $80 (one plane row), writes the address D5 + column * 2 + row * $80
 * and the cells from the upper block, $40 bytes apart, down to the plane's
 * last row; if the column wrapped (the row is not 0), the address D6
 * (the column at row 0) and the rest from the lower block; then the
 * increment back to 2.
 *
 * Every VDP write goes through the bus in the original's order, after the
 * time the original spends before it (nat_spend).
 *
 * The routine hands itself back at entry (nat_decline) when it would read
 * outside the cartridge and work RAM, read a word at an odd address (an
 * address error), or run in user mode; none happened on the route.
 *
 * Registers left as the original leaves them: D0.W = $FFFF, D1 = the
 * column offset << 16, D2 = the row offset << 16 with the low word $FFFF
 * (or 0 when nothing wrapped), D5 = the command with the column and row,
 * D6 = with the column only, A0 = $004092, A2 = $C00000, A5 and A6 past
 * the cells read. SR as on entry (restored from the stack), so the
 * condition codes too. The saved SR word is left below the return
 * address slot, where the original pushed it.
 *
 * Cycles: the original's, with MULU's 38 + 2 per set bit of $FFFC2C.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00003BE0u,
    SECTION = 0xFFFFFC44u,
    MAP_WIDTH = 0xFFFFFC2Cu,
    CAMERA_X = 0xFFFFFC46u,
    CAMERA_Y = 0xFFFFFC48u,
    BLOCK_TABLE = 0x00004092u,
    VDP_DATA = 0x00C00000u,
    VDP_CONTROL = 0x00C00004u,
    SR_SUPERVISOR = 0x2000u,
    ROW_STRIDE = 0x40u, /* bytes between a block's cells in one column */
};

static unsigned ones16(uint16_t v) {
    unsigned n = 0u;
    for (; v != 0u; v &= (uint16_t)(v - 1u)) n++;
    return n;
}

/* EXT.L then SWAP of a word. */
static uint32_t ext_swap(uint16_t v) {
    const uint32_t ext = nat_sx16(v);
    return (ext << 16) | (ext >> 16);
}

/* `count` words $40 apart from `addr`, readable and even? */
static bool cells_readable(m68k_t *cpu, uint32_t addr, uint32_t count) {
    if (count == 0u) return true;
    return (addr & 1u) == 0u && nat_host(cpu, addr, ROW_STRIDE * (count - 1u) + 2u) != 0;
}

uint32_t sor2_003be0_draw_column(m68k_t *cpu) {
    if ((cpu->sr & SR_SUPERVISOR) == 0u) return nat_decline(cpu, ENTRY);
    /* Everything up to the first VDP write reads memory only. */
    const uint16_t section = nat_r16(cpu, SECTION);
    const uint32_t header_at = cpu->a[0] + nat_sx16(section);
    if ((header_at & 1u) != 0u || nat_host(cpu, header_at, 2u) == 0) return nat_decline(cpu, ENTRY);
    uint32_t map = cpu->a[0] + nat_sx16(nat_r16(cpu, header_at));
    const uint16_t width = nat_r16(cpu, MAP_WIDTH);
    const uint16_t camera_x = (uint16_t)(0x150u - nat_r16(cpu, CAMERA_X)); /* NEG.W, ADDI.W #$150 */
    const uint16_t camera_y = nat_r16(cpu, CAMERA_Y);
    const uint16_t block_x = (uint16_t)((camera_x & 0xFF00u) >> 8);
    const uint32_t product = (uint32_t)((camera_y & 0xFF00u) >> 8) * width; /* MULU.W */
    const uint16_t block_at = (uint16_t)(product + block_x);
    map += nat_sx16(block_at);
    if (nat_host(cpu, map, 1u) == 0 || nat_host(cpu, map + nat_sx16(width), 1u) == 0) {
        return nat_decline(cpu, ENTRY);
    }
    const uint16_t upper = (uint16_t)((nat_r8(cpu, map) & 0x3Fu) << 2);
    const uint16_t lower = (uint16_t)((nat_r8(cpu, map + nat_sx16(width)) & 0x3Fu) << 2);
    uint32_t upper_cells = nat_r32(cpu, BLOCK_TABLE + nat_sx16(upper));
    uint32_t lower_cells = nat_r32(cpu, BLOCK_TABLE + nat_sx16(lower));
    const uint16_t cell_x = (uint16_t)((camera_x & 0xF8u) >> 2);
    const uint16_t cell_y = (uint16_t)((camera_y & 0xF8u) << 3);
    upper_cells += nat_sx16((uint16_t)(cell_y + cell_x));
    lower_cells += nat_sx16(cell_x);
    const uint16_t wrap = (uint16_t)((camera_y & 0xF8u) >> 3); /* rows after the wrap */
    const uint32_t first = 0x20u - wrap;                        /* rows before it */
    if (!cells_readable(cpu, upper_cells, first) || !cells_readable(cpu, lower_cells, wrap)) {
        return nat_decline(cpu, ENTRY);
    }
    const uint32_t column_x = ext_swap((uint16_t)((camera_x & 0x1F8u) >> 2));
    const uint32_t row_y = ext_swap((uint16_t)((camera_y & 0xF8u) << 4));
    const uint32_t at_column = cpu->d[5] + column_x;
    const uint32_t at_cell = at_column + row_y;

    const uint32_t sp = cpu->a[7];
    nat_w16(cpu, sp - 6u, cpu->sr); /* MOVE SR,-(A7) below the return address slot */
    cpu->d[0] = (cpu->d[0] & 0xFFFF0000u) | 0xFFFFu;
    cpu->d[1] = column_x;
    cpu->d[2] = (row_y & 0xFFFF0000u) | wrap;
    cpu->d[5] = at_cell;
    cpu->d[6] = at_column;
    cpu->a[0] = BLOCK_TABLE;
    cpu->a[2] = VDP_DATA;
    cpu->a[6] = lower_cells;

    /* MOVE SR, ORI SR, MOVE.W, ADDA.W, MOVE.W, MOVE.W, NEG, ADDI, ANDI, LSR #8, MOVE.W, ANDI.L, LSR #8 */
    uint32_t before = 14u + 20u + 12u + 18u + 12u + 12u + 4u + 8u + 8u + 22u + 12u + 16u + 22u;
    before += 38u + 2u * ones16(width); /* MULU.W D0,D2 */
    /* ADD.W, ADDA.W, MOVE.B, ANDI, LSL #2, MOVE.B, ANDI, LSL #2, LEA, MOVEA.L, MOVEA.L */
    before += 4u + 8u + 8u + 8u + 10u + 14u + 8u + 10u + 12u + 18u + 18u;
    /* MOVE.W, NEG, ADDI, ANDI, LSR #2, MOVE.W, ANDI, LSL #3, ADD.W, ADDA.W, ADDA.W */
    before += 12u + 4u + 8u + 8u + 10u + 12u + 8u + 12u + 4u + 8u + 8u;
    /* MOVE.W, NEG, ADDI, ANDI, LSR #2, EXT, SWAP, ADD.L, MOVE.L, MOVE.W, ANDI, LSL #4, EXT, SWAP, ADD.L */
    before += 12u + 4u + 8u + 8u + 10u + 4u + 4u + 8u + 4u + 12u + 8u + 14u + 4u + 4u + 8u;
    nat_spend(cpu, before);
    nat_w16(cpu, VDP_CONTROL, 0x8F80u); /* increment $80: down a column */
    nat_spend(cpu, 20u + 12u + 12u + 8u + 12u); /* that MOVE.W, LEA, MOVE.W, ANDI, LSR #3 */
    nat_w32(cpu, VDP_CONTROL, at_cell);
    nat_spend(cpu, 16u + 8u + 4u); /* that MOVE.L, MOVE.W #$1F, SUB.W */
    for (uint32_t row = 0u; row < first; row++) {
        if (row != 0u) nat_spend(cpu, 12u + 8u + 10u); /* MOVE.W, LEA, DBF taken */
        nat_w16(cpu, VDP_DATA, nat_r16(cpu, upper_cells));
        upper_cells += ROW_STRIDE;
    }
    cpu->a[5] = upper_cells;
    /* the last MOVE.W, LEA, DBF falling through, TST.W D2 */
    uint32_t after = 12u + 8u + 14u + 4u;
    if (wrap == 0u) {
        after += 10u; /* BEQ.W taken */
    } else {
        nat_spend(cpu, after + 12u); /* BEQ.W not taken */
        nat_w32(cpu, VDP_CONTROL, at_column);
        nat_spend(cpu, 16u + 4u); /* that MOVE.L, SUBQ.W */
        for (uint32_t row = 0u; row < wrap; row++) {
            if (row != 0u) nat_spend(cpu, 12u + 8u + 10u);
            nat_w16(cpu, VDP_DATA, nat_r16(cpu, lower_cells));
            lower_cells += ROW_STRIDE;
        }
        cpu->a[6] = lower_cells;
        cpu->d[2] |= 0xFFFFu;
        after = 12u + 8u + 14u;
    }
    nat_spend(cpu, after);
    nat_w16(cpu, VDP_CONTROL, 0x8F02u); /* increment back to 2 */
    return 20u + 16u;                   /* that MOVE.W, MOVE (A7)+,SR */
}
