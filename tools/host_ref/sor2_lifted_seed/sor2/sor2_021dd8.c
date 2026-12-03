/*
 * $021DD8: one fixed marker sprite for an object (EXP-0043).
 *
 * Input: A5 the object. A visible object (flag 4) with +$5E nonzero and
 * bit 15 of +$0A clear gets one sprite at (X + $70, +$24 + $7A), moved by
 * the camera like 020D0E's pieces when it scrolls with it, culled outside
 * X and Y $60-$1BF (wider in Y than 020D0E), and appended to the sprite
 * buffer unless it already holds $50 sprites. The sprite has size byte $0C
 * (4 cells wide, 1 tall) and tile attributes $06B4 OR $FFFC5E. What the
 * marker shows is not established; 020BDC makes the calls, for the
 * $FFEF00 objects or the $FFF600 group by bit 0 of $FFFC11.
 *
 * Needs: the object in work RAM; otherwise the CPU faults.
 *
 * Registers left as the original leaves them: an object that gets no
 * sprite try changes none; otherwise A3 = the buffer slot (after the sprite
 * when one is written), A0 = $FFFFFC1A, D0.W/D1.W = X/Y, D2 the flags byte
 * (or the camera index, or $0C00 + link when written), D3.W the tile
 * attributes when written.
 *
 * Condition codes: as the original leaves them on each path.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    SPRITE_COUNT = 0xFC14u,
    SPRITE_LIMIT = 0x50u,
    CAMERAS = 0xFC1Au,
    SPRITE_BASE_ATTR = 0xFC5Eu,
    SCROLL_Y_OFFSET = 0xFC64u,
};

uint32_t sor2_021dd8_marker_sprite(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[5];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_fault(cpu);
    }
    const unsigned entry_ccr = nat_ccr(cpu);
    if ((nat_ram_r8(ram, obj + 0x1Eu) & 0x10u) == 0u) {
        nat_set_ccr(cpu, entry_ccr | NAT_Z); /* BTST #4: Z set */
        return 24u;
    }
    const uint16_t marker = nat_ram_r16(ram, obj + 0x5Eu);
    if (marker == 0u) {
        nat_set_ccr(cpu, (entry_ccr & NAT_X) | NAT_Z); /* TST.W */
        return 46u;
    }
    if ((nat_ram_r8(ram, obj + 0x0Au) & 0x80u) != 0u) {
        nat_set_ccr(cpu, (entry_ccr & NAT_X) | nat_ccr_nz16(marker)); /* TST.W, BTST: Z clear */
        return 74u;
    }
    uint32_t cycles = 182u;
    uint32_t a3 = 0xFFFFEC80u + nat_sx16((uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) << 3));
    uint32_t d2 = cpu->d[2];
    uint16_t x = (uint16_t)(0x70u + nat_ram_r16(ram, obj + 0x02u));
    const uint16_t y24 = nat_ram_r16(ram, obj + 0x24u);
    uint16_t y = (uint16_t)(0x7Au + y24);
    unsigned x_flag = nat_ccr_add16(0x7Au, y24) & NAT_X; /* the last ADD/SUB to D1 */
    const uint8_t flags = nat_ram_r8(ram, obj + 0x1Eu);
    d2 = nat_with_b(d2, flags);
    if ((flags & 0x04u) != 0u) {
        d2 = nat_with_w(d2, (uint16_t)(flags & 0x08u));
        const uint32_t camera = CAMERAS + (flags & 0x08u);
        x = (uint16_t)(x + nat_ram_r16(ram, camera));
        y = (uint16_t)(y - nat_ram_r16(ram, SCROLL_Y_OFFSET));
        const uint16_t camera_y = nat_ram_r16(ram, camera + 4u);
        x_flag = nat_ccr_sub16(y, camera_y) & NAT_X;
        y = (uint16_t)(y - camera_y);
        cycles += 56u;
    } else {
        cycles += 10u;
    }
    cpu->a[0] = 0xFFFFFC1Au;
    cpu->d[0] = nat_with_w(cpu->d[0], x);
    cpu->d[1] = nat_with_w(cpu->d[1], y);
    /* The culling compares leave N Z V C; X stays from the last add or subtract. */
    if (x < 0x60u) {
        nat_set_ccr(cpu, x_flag | nat_ccr_cmp16(x, 0x60u));
        cycles += 18u;
    } else if (x >= 0x1C0u) {
        nat_set_ccr(cpu, x_flag | nat_ccr_cmp16(x, 0x1C0u));
        cycles += 34u;
    } else if (y < 0x60u) {
        nat_set_ccr(cpu, x_flag | nat_ccr_cmp16(y, 0x60u));
        cycles += 50u;
    } else if (y >= 0x1C0u) {
        nat_set_ccr(cpu, x_flag | nat_ccr_cmp16(y, 0x1C0u));
        cycles += 66u;
    } else if (nat_ram_r16(ram, SPRITE_COUNT) == SPRITE_LIMIT) {
        nat_set_ccr(cpu, x_flag | NAT_Z);
        cycles += 64u + 26u;
    } else {
        const uint16_t link = (uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) + 1u);
        nat_ram_w16(ram, SPRITE_COUNT, link);
        d2 = nat_with_w(d2, (uint16_t)(0x0C00u + link));
        const uint16_t attr = (uint16_t)(0x06B4u | nat_ram_r16(ram, SPRITE_BASE_ATTR));
        cpu->d[3] = nat_with_w(cpu->d[3], attr);
        nat_ram_w16(ram, a3, y);
        nat_ram_w16(ram, a3 + 2u, (uint16_t)d2);
        nat_ram_w16(ram, a3 + 4u, attr);
        nat_ram_w16(ram, a3 + 6u, x);
        a3 += 8u;
        /* X from ADD.W $FC14,D2; N Z V C from the last MOVE (X) */
        nat_set_ccr(cpu, (nat_ccr_add16(0x0C00u, link) & NAT_X) | nat_ccr_nz16(x));
        cycles += 64u + 28u + 88u;
    }
    cpu->d[2] = d2;
    cpu->a[3] = a3;
    return cycles;
}
