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
 * Leaves: D4-D7, A1, A2, A4-A7 unchanged.
 * Scratch: D0-D3, A0, A3 (no caller reads them after the call).
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    SPRITE_BUFFER = 0xEC80u,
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
    if ((nat_ram_r8(ram, obj + 0x1Eu) & 0x10u) == 0u) {
        return 24u;
    }
    if (nat_ram_r16(ram, obj + 0x5Eu) == 0u) {
        return 46u;
    }
    if ((nat_ram_r8(ram, obj + 0x0Au) & 0x80u) != 0u) {
        return 74u;
    }
    uint32_t cycles = 182u;
    const uint32_t out = SPRITE_BUFFER + nat_sx16((uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) << 3));
    uint16_t x = (uint16_t)(0x70u + nat_ram_r16(ram, obj + 0x02u));
    uint16_t y = (uint16_t)(0x7Au + nat_ram_r16(ram, obj + 0x24u));
    const uint8_t flags = nat_ram_r8(ram, obj + 0x1Eu);
    if ((flags & 0x04u) != 0u) {
        const uint32_t camera = CAMERAS + (flags & 0x08u);
        x = (uint16_t)(x + nat_ram_r16(ram, camera));
        y = (uint16_t)(y - nat_ram_r16(ram, SCROLL_Y_OFFSET) - nat_ram_r16(ram, camera + 4u));
        cycles += 56u;
    } else {
        cycles += 10u;
    }
    if (x < 0x60u) return cycles + 18u;
    if (x >= 0x1C0u) return cycles + 34u;
    if (y < 0x60u) return cycles + 50u;
    if (y >= 0x1C0u) return cycles + 66u;
    cycles += 64u;
    if (nat_ram_r16(ram, SPRITE_COUNT) == SPRITE_LIMIT) {
        return cycles + 26u;
    }
    const uint16_t link = (uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) + 1u);
    nat_ram_w16(ram, SPRITE_COUNT, link);
    nat_ram_w16(ram, out, y);
    nat_ram_w16(ram, out + 2u, (uint16_t)(0x0C00u + link));
    nat_ram_w16(ram, out + 4u, (uint16_t)(0x06B4u | nat_ram_r16(ram, SPRITE_BASE_ATTR)));
    nat_ram_w16(ram, out + 6u, x);
    return cycles + 28u + 88u;
}
