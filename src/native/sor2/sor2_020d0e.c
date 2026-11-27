/*
 * $020D0E: build the sprite table entries for one object (EXP-0043).
 *
 * Input: A5 the object. Uses the object's current animation frame: the
 * script at +$12 holds, at +$1C + 2, a pointer to the frame. A frame is
 *   +0 word   pieces - 1
 *   +2 long   extra data, copied to the object's +$B4 when flag 7 is set
 *   +6 ...    pieces of 6 bytes: X offset when mirrored, X offset, Y offset
 *             (signed bytes), size byte, tile word
 * Each piece is placed at the object's position (+$80, the sprite table's
 * origin), moved by the camera when the object scrolls with it, culled
 * when its corner is outside X $60-$1BF or Y $60-$16F, and appended to the
 * sprite buffer at $FFEC80 with the next link number. The routine stops
 * when the buffer holds $50 sprites.
 *
 * Before that, a frame timer and frame count both at 1 (the script's last
 * tick) set flag 0; an object without flag 4 (visible) draws nothing.
 *
 * Needs: the object in work RAM and the frame's pieces in the cartridge or
 * work RAM (always so on the measured route); otherwise the CPU faults.
 *
 * Leaves: D6, A4-A7 unchanged (the callers' loop counter and pointers).
 * Scratch: D0-D5, D7, A0-A3 (the original leaves piece values in them; no
 * caller reads them after the call).
 *
 * Cycles: the original's instruction times summed per path (the callers'
 * BSR/JSR and the RTS are charged by the runtime). A piece costs 198-296
 * cycles when it is culled and 382-432 when it is drawn.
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
    PIECE_SIZE = 6u,
};

#ifdef SOR2_MUTANT
/* A deliberately broken copy for the replay harness: every piece one line low. */
#define PIECE_ORIGIN_Y 0x81u
#else
#define PIECE_ORIGIN_Y 0x80u
#endif

uint32_t sor2_020d0e_build_sprites(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[5];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_fault(cpu);
    }
    uint32_t cycles;

    /* The script's last tick: frame timer and frame count both 1. */
    if (nat_ram_r16(ram, obj + 0x16u) != 1u) {
        cycles = 26u;
    } else if (nat_ram_r16(ram, obj + 0x18u) != 1u) {
        cycles = 50u;
    } else {
        nat_ram_w8(ram, obj + 0x1Eu, (uint8_t)(nat_ram_r8(ram, obj + 0x1Eu) | 0x01u));
        cycles = 68u;
    }
    const uint8_t flags = nat_ram_r8(ram, obj + 0x1Eu);
    if ((flags & 0x10u) == 0u) {
        return cycles + 24u; /* not visible */
    }
    cycles += 26u;

    const uint32_t script = nat_ram_r32(ram, obj + 0x12u);
    const uint32_t frame = nat_r32(cpu, script + nat_sx16(nat_ram_r16(ram, obj + 0x1Cu)) + 2u);
    uint16_t pieces_left = nat_r16(cpu, frame); /* a DBF count: pieces - 1 */
    if ((flags & 0x80u) != 0u) {
        nat_ram_w32(ram, obj + 0xB4u, nat_r32(cpu, frame + 2u));
        cycles += 70u + 26u;
    } else {
        cycles += 70u;
    }
    cycles += 10u + 60u;
    const uint8_t *piece = nat_host(cpu, frame + 6u, PIECE_SIZE * ((uint32_t)pieces_left + 1u));
    if (piece == 0) {
        return nat_fault(cpu);
    }

    uint32_t out = SPRITE_BUFFER + nat_sx16((uint16_t)(nat_ram_r16(ram, SPRITE_COUNT) << 3));
    for (;; piece += PIECE_SIZE) {
        if (nat_ram_r16(ram, SPRITE_COUNT) == SPRITE_LIMIT) {
            return cycles + 26u;
        }
        uint16_t mirror;
        int8_t dx;
        if ((nat_ram_r8(ram, obj + 0x0Fu) & 0x01u) == 0u) {
            dx = (int8_t)piece[1];
            mirror = 0u;
            cycles += 24u + 52u;
        } else {
            dx = (int8_t)piece[0];
            mirror = 0x0800u; /* the sprite's horizontal flip bit */
            cycles += 24u + 48u;
        }
        uint16_t x = (uint16_t)((uint16_t)(int16_t)dx + 0x80u + nat_ram_r16(ram, obj + 0x02u));
        uint16_t y = (uint16_t)((uint16_t)(int16_t)(int8_t)piece[2] + PIECE_ORIGIN_Y +
                                nat_ram_r16(ram, obj + 0x06u));
        const uint8_t draw_flags = nat_ram_r8(ram, obj + 0x1Eu);
        cycles += 84u;
        if ((draw_flags & 0x04u) != 0u) {
            const uint32_t camera = CAMERAS + (draw_flags & 0x08u);
            x = (uint16_t)(x + nat_ram_r16(ram, camera));
            y = (uint16_t)(y - nat_ram_r16(ram, SCROLL_Y_OFFSET) - nat_ram_r16(ram, camera + 4u));
            cycles += 56u;
        } else {
            cycles += 10u;
        }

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
            uint16_t attr = (uint16_t)(nat_be16(piece + 4u) + nat_ram_r16(ram, obj + 0x0Au));
            attr = (uint16_t)((attr ^ mirror) + nat_ram_r16(ram, SPRITE_BASE_ATTR));
            nat_ram_w16(ram, out, y);
            nat_ram_w16(ram, out + 2u, (uint16_t)(((uint16_t)piece[3] << 8) + link));
            nat_ram_w16(ram, out + 4u, attr);
            nat_ram_w16(ram, out + 6u, x);
            out += 8u;
            cycles += 64u + 138u;
        }

        if (pieces_left-- == 0u) {
            return cycles + 4u + 14u;
        }
        cycles += 4u + 10u;
    }
}
