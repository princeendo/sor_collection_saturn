/*
 * $021E98: an object's effect sprite, and its countdown (EXP-0043).
 *
 * Input: A5 the object (the $FFEF00 and $FFF700 groups, from 020BDC).
 * While bit 3 of +$49 is set the object has an effect sprite: its frame
 * byte (+$6C, even part) selects tile attributes and a size word from two
 * word tables beside the code ($021E6C and $021E82, in the cartridge). The
 * size word's high byte is the sprite size; its low byte is half the
 * sprite's extent, subtracted from both coordinates to centre it.
 *
 * Frames $0C and up are placed at the object's second position (+$20,
 * +$24); lower frames at the object's position offset by +$6E in X (toward
 * the facing side) and up by +$70. Both move with the second camera record
 * ($FFFC22/$FFFC26) and $FFFC64. The sprite is culled like 020D0E's pieces
 * and appended without checking the $50 limit (as the original does).
 *
 * Then, unless the game is paused, the frame byte and the lifetime byte
 * (+$6D) count down; when the lifetime goes negative, bit 3 of +$49 is
 * cleared. Both happen whether or not a sprite was drawn.
 *
 * Needs: the object in work RAM; otherwise the CPU faults.
 *
 * Registers left as the original leaves them: none change without an
 * effect sprite; with one, A3 = the buffer slot (after the sprite when one
 * is written), D4.W = the frame byte & $FE, D7.W = the tile attributes,
 * D2.W = the size byte << 8 (+ link when written), D3.W = the half extent,
 * D0.W/D1.W = X/Y.
 *
 * Condition codes: as the original leaves them on each path.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    SPRITE_COUNT = 0xFC14u,
    PAUSED = 0xFC3Fu,
    CAMERA2_X = 0xFC22u,
    CAMERA2_Y = 0xFC26u,
    SPRITE_BASE_ATTR = 0xFC5Eu,
    SCROLL_Y_OFFSET = 0xFC64u,
    EFFECT_ATTRS = 0x00021E6Cu, /* in the cartridge */
    EFFECT_SIZES = 0x00021E82u, /* in the cartridge */
};

/* Draw the effect sprite; returns its cycles and the X flag it leaves. */
static uint32_t draw_effect(m68k_t *cpu, uint8_t *ram, uint32_t obj, unsigned *x_flag) {
    uint32_t cycles = 136u;
    uint32_t a3 = 0xFFFFEC80u + nat_sx16((uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) << 3));
    const uint8_t frame = nat_ram_r8(ram, obj + 0x6Cu);
    const uint16_t index = (uint16_t)(frame & 0xFEu);
    const uint16_t attr = (uint16_t)(nat_r16(cpu, EFFECT_ATTRS + index) | nat_ram_r16(ram, SPRITE_BASE_ATTR));
    const uint16_t size = nat_r16(cpu, EFFECT_SIZES + index);
    const uint16_t half = (uint16_t)(size & 0x00FFu);
    cpu->d[4] = nat_with_w(cpu->d[4], index);
    cpu->d[7] = nat_with_w(cpu->d[7], attr);
    cpu->d[3] = nat_with_w(cpu->d[3], half);
    uint16_t size_link = (uint16_t)(size & 0xFF00u);
    uint16_t x;
    uint16_t y;
    if (frame >= 0x0Cu) {
        y = (uint16_t)(nat_ram_r16(ram, obj + 0x24u) + 0x80u - nat_ram_r16(ram, SCROLL_Y_OFFSET) -
                       nat_ram_r16(ram, CAMERA2_Y));
        x = (uint16_t)(nat_ram_r16(ram, obj + 0x20u) + 0x80u + nat_ram_r16(ram, CAMERA2_X));
        cycles += 94u;
    } else {
        y = (uint16_t)(nat_ram_r16(ram, obj + 0x06u) + 0x80u - nat_ram_r16(ram, SCROLL_Y_OFFSET) -
                       nat_ram_r16(ram, CAMERA2_Y) - nat_ram_r16(ram, obj + 0x70u));
        x = (uint16_t)(nat_ram_r16(ram, obj + 0x02u) + 0x80u + nat_ram_r16(ram, CAMERA2_X));
        if ((nat_ram_r8(ram, obj + 0x0Fu) & 0x01u) != 0u) {
            x = (uint16_t)(x + nat_ram_r16(ram, obj + 0x6Eu));
            cycles += 136u;
        } else {
            x = (uint16_t)(x - nat_ram_r16(ram, obj + 0x6Eu));
            cycles += 144u;
        }
        x = (uint16_t)(x - half);
        cycles += 4u;
    }
    *x_flag = nat_ccr_sub16(y, half) & NAT_X; /* SUB.W D3,D1 */
    y = (uint16_t)(y - half);
    cycles += 4u;

    if (x < 0x60u) {
        cycles += 18u;
    } else if (x >= 0x1C0u) {
        cycles += 34u;
    } else if (y < 0x60u) {
        cycles += 50u;
    } else if (y >= 0x170u) {
        cycles += 66u;
    } else {
        const uint16_t link = (uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) + 1u);
        nat_ram_w16(ram, SPRITE_COUNT, link);
        *x_flag = nat_ccr_add16(size_link, link) & NAT_X; /* ADD.W $FC14,D2 */
        size_link = (uint16_t)(size_link + link);
        nat_ram_w16(ram, a3, y);
        nat_ram_w16(ram, a3 + 2u, size_link);
        nat_ram_w16(ram, a3 + 4u, attr);
        nat_ram_w16(ram, a3 + 6u, x);
        a3 += 8u;
        cycles += 64u + 60u;
    }
    cpu->d[0] = nat_with_w(cpu->d[0], x);
    cpu->d[1] = nat_with_w(cpu->d[1], y);
    cpu->d[2] = nat_with_w(cpu->d[2], size_link);
    cpu->a[3] = a3;
    return cycles;
}

uint32_t sor2_021e98_effect_sprite(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[5];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_fault(cpu);
    }
    uint32_t cycles;
    unsigned x_flag = nat_ccr(cpu) & NAT_X;
    if ((nat_ram_r8(ram, obj + 0x49u) & 0x08u) == 0u) {
        cycles = 26u;
    } else {
        cycles = 28u + draw_effect(cpu, ram, obj, &x_flag);
    }
    const uint8_t paused = nat_ram_r8(ram, PAUSED);
    if (paused != 0u) {
        nat_set_ccr(cpu, x_flag | nat_ccr_nz8(paused)); /* TST.B */
        return cycles + 22u;
    }
    nat_ram_w8(ram, obj + 0x6Cu, (uint8_t)(nat_ram_r8(ram, obj + 0x6Cu) - 1u));
    const uint8_t life = nat_ram_r8(ram, obj + 0x6Du);
    const unsigned sub = nat_ccr_sub8(life, 1u); /* SUBQ.B #1,$6D(A5) */
    nat_ram_w8(ram, obj + 0x6Du, (uint8_t)(life - 1u));
    if ((sub & NAT_N) != 0u) {
        const uint8_t effects = nat_ram_r8(ram, obj + 0x49u);
        nat_ram_w8(ram, obj + 0x49u, (uint8_t)(effects & ~0x08u));
        /* Z from BCLR #3: set when the bit was clear */
        nat_set_ccr(cpu, (sub & ~NAT_Z) | ((effects & 0x08u) ? 0u : NAT_Z));
        return cycles + 82u;
    }
    nat_set_ccr(cpu, sub);
    return cycles + 60u;
}
