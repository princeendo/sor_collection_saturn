/*
 * $003CCA: write one row of 44 cells of a scroll plane to the VDP (task
 * 10, EXP-0050 batch 4). Called from $003912 when the camera crosses an
 * 8-pixel row; the column counterpart is $003BE0.
 *
 * Inputs: A0 the stage's map header list, D4 the row's offset below the
 * camera in pixels, D5 the VDP write command of the plane's first cell;
 * work RAM $FFFC44 (section), $FFFC2C (map width in blocks), $FFFC46
 * (camera X), $FFFC48 (camera Y). The VDP's increment is 2 (one cell).
 *
 * With interrupts masked (the SR saved on the stack and restored at the
 * end), it finds the map row for the section (A0 += the word at
 * A0 + $FC44), three blocks side by side in the map under the row, and
 * from the long table at $004092 their cell data (A5, A6, A4), offset to
 * the row (and the first to the column). It writes the address
 * D5 + column * 2 + row * $80 and the cells of the first block from the
 * column to the plane's right edge (32 - c cells, c the cell column);
 * then the address of the row's other half (D6) and the second block's
 * cells: c + 12 of them when c is at most $14, else all 32, then the
 * address D7 (back in the first half) and c - 20 cells of the third.
 *
 * Every VDP write goes through the bus in the original's order, after the
 * time the original spends before it (nat_spend).
 *
 * The routine hands itself back at entry (nat_decline) when it would read
 * outside the cartridge and work RAM, read a word at an odd address (an
 * address error), or run in user mode; none happened on the route.
 *
 * Registers left as the original leaves them: D0.W = $FFFF, D1 = bit 22
 * the other half of the row, D2 = the row offset << 16 | $FFFF, D3.W the
 * third block's table offset, D5 = the command with column and row, D6
 * the other half's, D7 the first half's, A0 = $004092, A2 = $C00000, A5,
 * A6, A4 past the cells read (or at the third block's first cell). SR as
 * on entry (restored from the stack), so the condition codes too. The
 * saved SR word is left below the return address slot.
 *
 * Cycles: the original's, with MULU's 38 + 2 per set bit of $FFFC2C.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00003CCAu,
    SECTION = 0xFFFFFC44u,
    MAP_WIDTH = 0xFFFFFC2Cu,
    CAMERA_X = 0xFFFFFC46u,
    CAMERA_Y = 0xFFFFFC48u,
    BLOCK_TABLE = 0x00004092u,
    VDP_DATA = 0x00C00000u,
    VDP_CONTROL = 0x00C00004u,
    SR_SUPERVISOR = 0x2000u,
    HALF = 0x00400000u, /* bit 6 of the cell column, as a command offset */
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

/* `count` consecutive words from `addr`, readable and even? */
static bool cells_readable(m68k_t *cpu, uint32_t addr, uint32_t count) {
    if (count == 0u) return true;
    return (addr & 1u) == 0u && nat_host(cpu, addr, 2u * count) != 0;
}

/* `count` cells from *src to the VDP data port, the first after `lead`
 * cycles, each next one after the previous MOVE.W and a taken DBF. */
static void write_cells(m68k_t *cpu, uint32_t *src, uint32_t count, uint32_t lead) {
    for (uint32_t i = 0u; i < count; i++) {
        nat_spend(cpu, i == 0u ? lead : 12u + 10u);
        nat_w16(cpu, VDP_DATA, nat_r16(cpu, *src));
        *src += 2u;
    }
}

uint32_t sor2_003cca_draw_row(m68k_t *cpu) {
    if ((cpu->sr & SR_SUPERVISOR) == 0u) return nat_decline(cpu, ENTRY);
    /* Everything up to the first VDP write reads memory only. */
    const uint16_t section = nat_r16(cpu, SECTION);
    const uint32_t header_at = cpu->a[0] + nat_sx16(section);
    if ((header_at & 1u) != 0u || nat_host(cpu, header_at, 2u) == 0) return nat_decline(cpu, ENTRY);
    uint32_t map = cpu->a[0] + nat_sx16(nat_r16(cpu, header_at));
    const uint16_t width = nat_r16(cpu, MAP_WIDTH);
    const uint16_t camera_x = (uint16_t)(0u - nat_r16(cpu, CAMERA_X)); /* NEG.W */
    const uint16_t row_y = (uint16_t)(nat_r16(cpu, CAMERA_Y) + nat_dw(cpu, 4u));
    const uint16_t block_x = (uint16_t)((camera_x & 0xFF00u) >> 8);
    const uint32_t product = (uint32_t)((row_y & 0xFF00u) >> 8) * width; /* MULU.W */
    map += nat_sx16((uint16_t)(product + block_x));
    if (nat_host(cpu, map, 3u) == 0) return nat_decline(cpu, ENTRY);
    const uint16_t first_block = (uint16_t)((nat_r8(cpu, map) & 0x3Fu) << 2);
    const uint16_t second_block = (uint16_t)((nat_r8(cpu, map + 1u) & 0x3Fu) << 2);
    const uint16_t third_block = (uint16_t)((nat_r8(cpu, map + 2u) & 0x3Fu) << 2);
    uint32_t first = nat_r32(cpu, BLOCK_TABLE + nat_sx16(first_block));
    uint32_t second = nat_r32(cpu, BLOCK_TABLE + nat_sx16(second_block));
    uint32_t third = nat_r32(cpu, BLOCK_TABLE + nat_sx16(third_block));
    const uint16_t cell_y = (uint16_t)((row_y & 0xF8u) << 3);
    first += nat_sx16((uint16_t)(((camera_x & 0xF8u) >> 2) + cell_y));
    second += nat_sx16(cell_y);
    third += nat_sx16(cell_y);
    const uint16_t column = (uint16_t)((camera_x & 0xF8u) >> 3); /* cell column, 0-31 */
    const uint32_t in_first = 0x20u - column;
    const bool short_second = column <= 0x14u;
    const uint32_t in_second = short_second ? column + 12u : 0x20u;
    const uint32_t in_third = short_second ? 0u : column - 20u;
    if (!cells_readable(cpu, first, in_first) || !cells_readable(cpu, second, in_second) ||
        !cells_readable(cpu, third, in_third)) {
        return nat_decline(cpu, ENTRY);
    }
    const uint32_t column_x = ext_swap((uint16_t)((camera_x & 0x1F8u) >> 2));
    const uint32_t row_at = ext_swap((uint16_t)((row_y & 0xF8u) << 4));
    const uint32_t base = cpu->d[5];
    const uint32_t this_half = column_x & HALF;
    const uint32_t other_half = (this_half + HALF) & HALF;
    const uint32_t at_cell = base + column_x + row_at;
    const uint32_t at_other = base + other_half + row_at;
    const uint32_t at_this = base + this_half + row_at;

    const uint32_t sp = cpu->a[7];
    nat_w16(cpu, sp - 6u, cpu->sr); /* MOVE SR,-(A7) below the return address slot */
    cpu->d[0] = (cpu->d[0] & 0xFFFF0000u) | 0xFFFFu;
    cpu->d[1] = other_half;
    cpu->d[2] = (row_at & 0xFFFF0000u) | 0xFFFFu;
    cpu->d[3] = nat_with_w(cpu->d[3], third_block);
    cpu->d[5] = at_cell;
    cpu->d[6] = at_other;
    cpu->d[7] = at_this;
    cpu->a[0] = BLOCK_TABLE;
    cpu->a[2] = VDP_DATA;

    /* MOVE SR, ORI SR, MOVE.W, ADDA.W, MOVE.W, MOVE.W, NEG, ANDI, LSR #8, MOVE.W, ADD.W, ANDI.L, LSR #8 */
    uint32_t before = 14u + 20u + 12u + 18u + 12u + 12u + 4u + 8u + 22u + 12u + 4u + 16u + 22u;
    before += 38u + 2u * ones16(width); /* MULU.W D0,D2 */
    /* ADD.W, ADDA.W, three MOVE.B/ANDI/LSL #2, LEA, three MOVEA.L */
    before += 4u + 8u + (8u + 8u + 10u) + (12u + 8u + 10u) + (12u + 8u + 10u) + 12u + 3u * 18u;
    /* MOVE.W, NEG, ANDI, LSR #2, MOVE.W, ADD.W, ANDI, LSL #3, ADD.W, three ADDA.W, two MOVE.L */
    before += 12u + 4u + 8u + 10u + 12u + 4u + 8u + 12u + 4u + 3u * 8u + 4u + 4u;
    /* MOVE.W, NEG, ANDI, LSR #2, MOVE.W, ADD.W, ANDI, LSL #4, EXT, SWAP, ADD.L, EXT, SWAP, ADD.L */
    before += 12u + 4u + 8u + 10u + 12u + 4u + 8u + 14u + 4u + 4u + 8u + 4u + 4u + 8u;
    /* ANDI.L, ADD.L, ADD.L, ADDI.L, ANDI.L, ADD.L, ADD.L, LEA, MOVE.W, NEG, ANDI, LSR #3 */
    before += 16u + 8u + 8u + 16u + 16u + 8u + 8u + 12u + 12u + 4u + 8u + 12u;
    nat_spend(cpu, before);
    nat_w32(cpu, VDP_CONTROL, at_cell);
    write_cells(cpu, &first, in_first, 16u + 8u + 4u); /* that MOVE.L, MOVE.W #$1F, SUB.W */
    cpu->a[5] = first;
    nat_spend(cpu, 12u + 14u); /* the last MOVE.W, DBF falling through */
    nat_w32(cpu, VDP_CONTROL, at_other);
    if (short_second) {
        /* that MOVE.L, CMPI.W, BHI.W not taken, ADDI.W */
        write_cells(cpu, &second, in_second, 16u + 8u + 12u + 8u);
        cpu->a[6] = second;
        cpu->a[4] = third;
        return 12u + 14u + 16u; /* the last MOVE.W, DBF, MOVE (A7)+,SR */
    }
    /* that MOVE.L, CMPI.W, BHI.W taken, MOVE.W #$1F */
    write_cells(cpu, &second, in_second, 16u + 8u + 10u + 8u);
    cpu->a[6] = second;
    nat_spend(cpu, 12u + 14u);
    nat_w32(cpu, VDP_CONTROL, at_this);
    write_cells(cpu, &third, in_third, 16u + 8u); /* that MOVE.L, SUBI.W */
    cpu->a[4] = third;
    return 12u + 14u + 16u;
}
