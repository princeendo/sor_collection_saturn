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
 * Needs: the object in work RAM, and each piece the loop reaches in the
 * cartridge or work RAM (always so on the measured route); otherwise the
 * CPU faults.
 *
 * Registers left as the original leaves them (every path): an invisible
 * object changes none. Otherwise A1 = the script, A2 = frame + 4,
 * A0 = $FFFFFC1A, A3 = the buffer slot after the last sprite written,
 * D5.W = $FFFF (or the count left when the buffer filled), D4.W = 6 *
 * pieces looked at, and D0.W/D1.W (X, Y), D2 (flags byte, camera index or
 * size/link), D3.W (tile attributes of the last sprite written) and D7.W
 * (mirror bit) from the last piece. Only low words or bytes change, as in
 * the original's word and byte operations.
 *
 * Condition codes: as the original leaves them (from its last CMPI, BTST,
 * or ADDQ.W #6,D4; X from the last instruction that writes it).
 *
 * Cycles: the original's instruction times summed per path (the callers'
 * BSR/JSR and the RTS are charged by the runtime). A piece costs 198-296
 * cycles when it is culled and 382-432 when it is drawn.
 */
#include "../native.h"
#include "sor2.h"

enum {
    SPRITE_BUFFER = 0xFFFFEC80u,
    SPRITE_COUNT = 0xFC14u,
    SPRITE_LIMIT = 0x50u,
    CAMERAS = 0xFFFFFC1Au,
    SPRITE_BASE_ATTR = 0xFC5Eu,
    SCROLL_Y_OFFSET = 0xFC64u,
};

#ifdef SOR2_MUTANT
/* A deliberately broken copy for the replay harness: every piece one line low. */
#define PIECE_ORIGIN_Y 0x81u
#else
#define PIECE_ORIGIN_Y 0x80u
#endif

/* The registers the routine changes, kept as the 68000 holds them. */
typedef struct {
    uint32_t d0, d1, d2, d3, d4, d5, d7;
    uint32_t a0, a1, a2, a3;
} regs_t;

static uint32_t finish(m68k_t *cpu, const regs_t *r, uint32_t cycles) {
    cpu->d[0] = r->d0;
    cpu->d[1] = r->d1;
    cpu->d[2] = r->d2;
    cpu->d[3] = r->d3;
    cpu->d[4] = r->d4;
    cpu->d[5] = r->d5;
    cpu->d[7] = r->d7;
    cpu->a[0] = r->a0;
    cpu->a[1] = r->a1;
    cpu->a[2] = r->a2;
    cpu->a[3] = r->a3;
    return cycles;
}

uint32_t sor2_020d0e_build_sprites(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[5];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_fault(cpu);
    }
    uint32_t cycles;
    unsigned ccr; /* N, V, C of the last CMPI */

    /* The script's last tick: frame timer and frame count both 1. */
    const uint16_t timer = nat_ram_r16(ram, obj + 0x16u);
    if (timer != 1u) {
        ccr = nat_ccr_cmp16(timer, 1u);
        cycles = 26u;
    } else {
        const uint16_t frames = nat_ram_r16(ram, obj + 0x18u);
        ccr = nat_ccr_cmp16(frames, 1u);
        if (frames != 1u) {
            cycles = 50u;
        } else {
            nat_ram_w8(ram, obj + 0x1Eu, (uint8_t)(nat_ram_r8(ram, obj + 0x1Eu) | 0x01u));
            cycles = 68u;
        }
    }
    const uint8_t flags = nat_ram_r8(ram, obj + 0x1Eu);
    if ((flags & 0x10u) == 0u) {
        /* not visible: Z from BTST #4, N V C from the CMPI, X as it was */
        nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | (ccr & (NAT_N | NAT_V | NAT_C)) | NAT_Z);
        return cycles + 24u;
    }
    cycles += 26u;

    regs_t r = {
        cpu->d[0], cpu->d[1], cpu->d[2], cpu->d[3], cpu->d[4], cpu->d[5], cpu->d[7],
        cpu->a[0], cpu->a[1], cpu->a[2], cpu->a[3],
    };
    r.a1 = nat_ram_r32(ram, obj + 0x12u);                           /* the script */
    r.d0 = nat_with_w(r.d0, nat_ram_r16(ram, obj + 0x1Cu));         /* frame offset */
    const uint32_t frame = nat_r32(cpu, r.a1 + nat_sx16((uint16_t)r.d0) + 2u);
    r.d5 = nat_with_w(r.d5, nat_r16(cpu, frame));                   /* DBF count: pieces - 1 */
    if ((flags & 0x80u) != 0u) {
        nat_ram_w32(ram, obj + 0xB4u, nat_r32(cpu, frame + 2u));
        cycles += 70u + 26u;
    } else {
        cycles += 70u;
    }
    cycles += 10u + 60u;
    r.a2 = frame + 4u;
    const uint16_t count = nat_ram_r16(ram, SPRITE_COUNT);
    r.d0 = nat_with_w(r.d0, (uint16_t)(count << 3));
    /* X before the first ADDQ.W #6,D4: LSL.W #3's last bit out. */
    const unsigned lsl_x = (count & 0x2000u) ? NAT_X : 0u;
    bool looped = false;
    r.a3 = SPRITE_BUFFER + nat_sx16((uint16_t)r.d0);
    r.d4 = nat_with_w(r.d4, 0u);
    r.a0 = CAMERAS;

    for (;;) {
        if (nat_ram_r16(ram, SPRITE_COUNT) == SPRITE_LIMIT) {
            /* CMPI equal; X from the last ADDQ.W #6,D4 (carry: D4 now below 6) */
            const unsigned x_flag = looped ? (((uint16_t)r.d4 < 6u) ? NAT_X : 0u) : lsl_x;
            nat_set_ccr(cpu, x_flag | NAT_Z);
            return finish(cpu, &r, cycles + 26u);
        }
        /* The piece's 6 bytes: the 68000's 2(A2,D4.W) to 7(A2,D4.W). */
        const uint8_t *piece = nat_host(cpu, r.a2 + nat_sx16((uint16_t)r.d4) + 2u, 6u);
        if (piece == 0) {
            return nat_fault(cpu);
        }
        if ((nat_ram_r8(ram, obj + 0x0Fu) & 0x01u) == 0u) {
            r.d0 = nat_with_b(r.d0, piece[1]);
            r.d7 = nat_with_w(r.d7, 0u);
            cycles += 24u + 52u;
        } else {
            r.d0 = nat_with_b(r.d0, piece[0]);
            r.d7 = nat_with_w(r.d7, 0x0800u); /* the sprite's horizontal flip bit */
            cycles += 24u + 48u;
        }
        uint16_t x = (uint16_t)((uint16_t)(int16_t)(int8_t)r.d0 + 0x80u + nat_ram_r16(ram, obj + 0x02u));
        uint16_t y = (uint16_t)((uint16_t)(int16_t)(int8_t)piece[2] + PIECE_ORIGIN_Y +
                                nat_ram_r16(ram, obj + 0x06u));
        const uint8_t draw_flags = nat_ram_r8(ram, obj + 0x1Eu);
        r.d2 = nat_with_b(r.d2, draw_flags);
        cycles += 84u;
        if ((draw_flags & 0x04u) != 0u) {
            r.d2 = nat_with_w(r.d2, (uint16_t)(draw_flags & 0x08u));
            const uint32_t camera = CAMERAS + (draw_flags & 0x08u);
            x = (uint16_t)(x + nat_ram_r16(ram, camera));
            y = (uint16_t)(y - nat_ram_r16(ram, SCROLL_Y_OFFSET) - nat_ram_r16(ram, camera + 4u));
            cycles += 56u;
        } else {
            cycles += 10u;
        }
        r.d0 = nat_with_w(r.d0, x);
        r.d1 = nat_with_w(r.d1, y);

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
            r.d2 = nat_with_w(r.d2, (uint16_t)(((uint16_t)piece[3] << 8) + link));
            uint16_t attr = (uint16_t)(nat_be16(piece + 4u) + nat_ram_r16(ram, obj + 0x0Au));
            attr = (uint16_t)((attr ^ (uint16_t)r.d7) + nat_ram_r16(ram, SPRITE_BASE_ATTR));
            r.d3 = nat_with_w(r.d3, attr);
            nat_ram_w16(ram, r.a3, y);
            nat_ram_w16(ram, r.a3 + 2u, (uint16_t)r.d2);
            nat_ram_w16(ram, r.a3 + 4u, attr);
            nat_ram_w16(ram, r.a3 + 6u, x);
            r.a3 += 8u;
            cycles += 64u + 138u;
        }

        r.d4 = nat_with_w(r.d4, (uint16_t)(r.d4 + 6u));
        looped = true;
        r.d5 = nat_with_w(r.d5, (uint16_t)(r.d5 - 1u));
        if ((uint16_t)r.d5 == 0xFFFFu) {
            nat_set_ccr(cpu, nat_ccr_add16((uint16_t)(r.d4 - 6u), 6u)); /* ADDQ.W #6,D4 */
            return finish(cpu, &r, cycles + 4u + 14u);
        }
        cycles += 4u + 10u;
    }
}
