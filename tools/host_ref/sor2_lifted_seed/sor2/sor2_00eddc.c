/*
 * $00EDDC: move an object by its velocity and keep it inside the stage's
 * walkable area (EXP-0046).
 *
 * Input: A2 the object. Its X and Y are 16.16 fixed point at +$20 and +$24,
 * its velocity at +$40 and +$44 (cleared here once applied). The area comes
 * from the stage table at $00D890: the word at $FFFC42 (stage) selects a
 * list in it, and $FFFC44 * 8 (section) selects a row there:
 *   +$0 word  Y where a slanted edge starts (D1 at the end)
 *   +$2 word  lowest Y allowed when the X range at +$A applies
 *   +$4/+$6   X range of a slanted left edge (bit 0 of +$C)
 *   +$8/+$A   X range of a slanted right edge (bit 1 of +$C)
 *   +$C word  edge flags: bit 0 a left edge (bit 2: plain left wall at +$4),
 *             bit 1 a right edge
 * X is kept between -$40 and $1000 and inside the slanted edges (two X per
 * line of Y); Y is kept above $FFFC26 + $D8 (bottom) when moving down, and
 * below the row's top edge when moving up. The clamped position goes to
 * +$20/+$24, and with the camera offsets at +$5A/+$5E to the screen
 * position at +$02/+$06.
 *
 * Outputs: D5.B $FF when X was clamped, D3.B $FF when the slanted edge set X
 * (Y then keeps its old value). An object with bit 5 of +$49 that was
 * clamped in X also moves the object at +$86 (one it holds) to its own X
 * less an offset from a table at $005692 or $00561A (chosen by whether the
 * two face the same way).
 *
 * Only the path with bit 0 of +$C clear, and without the held object, ran
 * on EXP-0042's route (the first stage); the others were checked by replay
 * with the stage and the object's flags changed in the captures (EXP-0046).
 *
 * Needs: the object in work RAM, and the stage's list and row in the
 * cartridge or work RAM (they are in the cartridge); otherwise, before
 * anything is changed, it hands itself back to the 68000 code (nat_decline;
 * task 7), which reads wherever the original would.
 *
 * Registers left as the original leaves them: D0 = the new Y long plus
 * +$5E; D1.W the row's +$0 (or +$2); D2.W $FFFC26 + $D8; D3.B, D5.B as
 * above; D4.W the slanted edge's X when one was tested; D6.W the row's
 * flags (or its +$A or +$4 when Y moved up past a slanted edge); D7.W
 * section * 8; A0 the row's list; with the held object A1 the offset table
 * and A3 the held object.
 *
 * Condition codes: Z from the CLR.L of +$44, X from the add of +$5E.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000EDDCu,
    AREA_TABLE = 0x0000D890u,
    STAGE = 0xFC42u,
    SECTION = 0xFC44u,
    BOTTOM = 0xFC26u,
    X_MIN = 0xFFC0u,
    X_MAX = 0x1000u,
    HELD_OFFSETS_SAME = 0x00005692u,
    HELD_OFFSETS_OTHER = 0x0000561Au,
    ROW_BYTES = 14u,
};

static inline int16_t s16(uint16_t v) {
    return (int16_t)v;
}

uint32_t sor2_00eddc_move_in_area(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    const uint32_t obj = cpu->a[2];
    if (ram == 0 || !nat_in_wram(obj)) {
        return nat_decline(cpu, ENTRY);
    }
    uint32_t cycles = 174u;
    uint8_t clamped = 0u;  /* D5.B */
    uint8_t on_edge = 0u;  /* D3.B */
    uint16_t d4 = (uint16_t)cpu->d[4];
    bool d4_set = false;

    /* The row: A0 = the stage's list, D7.W = section * 8. */
    uint32_t list = AREA_TABLE + nat_sx16(nat_ram_r16(ram, STAGE));
    const uint8_t *const list_head = nat_host(cpu, list, 2u);
    if (list_head == 0) {
        return nat_decline(cpu, ENTRY);
    }
    list += nat_sx16(nat_be16(list_head));
    const uint16_t d7 = (uint16_t)(nat_ram_r16(ram, SECTION) << 3);
    const uint8_t *const row = nat_host(cpu, list + nat_sx16(d7), ROW_BYTES);
    if (row == 0) {
        return nat_decline(cpu, ENTRY);
    }
    uint16_t d6 = nat_be16(row + 0x0Cu);

    /* X: D0 = position + velocity, swapped (integer part in the low word). */
    const uint32_t x_long = nat_ram_r32(ram, obj + 0x20u) + nat_ram_r32(ram, obj + 0x40u);
    uint16_t x = (uint16_t)(x_long >> 16);
    bool skip_min = false; /* the left edge set X: no -$40 test */
    if ((d6 & 0x01u) != 0u) {
        cycles += 8u + 10u;
        if ((d6 & 0x04u) != 0u) {
            const uint16_t wall = nat_be16(row + 4u);
            cycles += 8u + 14u;
            if (s16(x) < s16(wall)) {
                x = wall;
                on_edge = 0xFFu;
                skip_min = true;
                cycles += 8u + 14u + 6u + 10u;
            } else {
                cycles += 10u;
            }
        } else {
            const uint16_t lo = nat_be16(row + 4u);
            const uint16_t hi = nat_be16(row + 6u);
            cycles += 10u + 14u;
            if (s16(x) < s16(lo)) {
                cycles += 10u;
            } else if (cycles += 8u + 14u, s16(x) >= s16(hi)) {
                cycles += 10u;
            } else {
                /* The edge's X at the object's Y: hi - 2 * (Y - top). */
                d4 = (uint16_t)(nat_ram_r16(ram, obj + 0x24u) - nat_be16(row));
                d4 = (uint16_t)(hi - (uint16_t)(d4 + d4));
                d4_set = true;
                cycles += 8u + 12u + 14u + 4u + 4u + 14u + 4u;
                if (s16(d4) >= s16(X_MAX)) {
                    cycles += 10u;
                } else if (cycles += 8u + 4u, s16(x) > s16(d4)) {
                    skip_min = true;
                    cycles += 10u;
                } else {
                    x = d4;
                    on_edge = 0xFFu;
                    clamped = 0xFFu;
                    skip_min = true;
                    cycles += 8u + 4u + 6u + 6u + 10u;
                }
            }
        }
    } else {
        cycles += 10u;
    }
    if (!skip_min) {
        cycles += 4u;
        if (s16(x) > s16(X_MIN)) {
            cycles += 10u;
        } else {
            x = X_MIN;
            clamped = 0xFFu;
            cycles += 8u + 4u + 6u;
        }
    }
    cycles += 10u;
    bool skip_max = false;
    if ((d6 & 0x02u) != 0u) {
        const uint16_t lo = nat_be16(row + 8u);
        const uint16_t hi = nat_be16(row + 0x0Au);
        cycles += 8u + 14u;
        if (s16(x) < s16(lo)) {
            cycles += 10u;
        } else if (cycles += 8u + 14u, s16(x) >= s16(hi)) {
            cycles += 10u;
        } else {
            /* The edge's X at the object's Y: lo + 2 * (Y - top). */
            d4 = (uint16_t)(nat_ram_r16(ram, obj + 0x24u) - nat_be16(row));
            d4 = (uint16_t)((uint16_t)(d4 + d4) + lo);
            d4_set = true;
            cycles += 8u + 12u + 14u + 4u + 14u + 4u;
            if (s16(d4) >= s16(X_MAX)) {
                cycles += 10u;
            } else {
                cycles += 8u + 4u;
                skip_max = true;
                if (s16(x) < s16(d4)) {
                    cycles += 10u;
                } else {
                    x = d4;
                    on_edge = 0xFFu;
                    clamped = 0xFFu;
                    cycles += 8u + 4u + 6u + 6u + 10u;
                }
            }
        }
    } else {
        cycles += 10u;
    }
    if (!skip_max) {
        cycles += 4u;
        if (s16(x) < s16(X_MAX)) {
            cycles += 10u;
        } else {
            x = X_MAX;
            clamped = 0xFFu;
            cycles += 8u + 4u + 6u;
        }
    }
    const uint32_t new_x = ((uint32_t)x << 16) | (x_long & 0xFFFFu);
    nat_ram_w32(ram, obj + 0x20u, new_x);
    nat_ram_w32(ram, obj + 0x02u, new_x + nat_ram_r32(ram, obj + 0x5Au));
    nat_ram_w32(ram, obj + 0x40u, 0u);
    cycles += 4u + 16u + 18u + 16u + 24u + 4u;

    /* The held object follows when X was clamped. */
    if (clamped != 0u) {
        cycles += 8u + 16u;
        if ((nat_ram_r8(ram, obj + 0x49u) & 0x20u) != 0u) {
            const uint32_t held = nat_ram_r32(ram, obj + 0x86u);
            const uint16_t facing = nat_ram_r16(ram, obj + 0x0Eu);
            cpu->a[3] = held;
            cycles += 8u + 16u + 12u + 12u + 4u + 10u;
            uint32_t offsets;
            if (((facing ^ nat_r16(cpu, held + 0x0Eu)) & 1u) != 0u) {
                offsets = HELD_OFFSETS_OTHER;
                cycles += 10u + 12u;
            } else {
                offsets = HELD_OFFSETS_SAME;
                cycles += 8u + 12u + 10u;
            }
            cpu->a[1] = offsets;
            const uint16_t index = (uint16_t)(((facing & 1u) + nat_ram_r16(ram, obj + 0x0Cu)) * 2u);
            const uint16_t held_x =
                (uint16_t)(nat_ram_r16(ram, obj + 0x20u) - nat_r16(cpu, offsets + nat_sx16(index)));
            nat_w16(cpu, held + 0x20u, held_x);
            cycles += 12u + 12u + 8u + 12u + 4u + 14u + 12u;
        } else {
            cycles += 10u;
        }
    } else {
        cycles += 10u;
    }

    /* Y. */
    const uint16_t bottom = (uint16_t)(nat_ram_r16(ram, BOTTOM) + 0xD8u);
    uint16_t d1 = nat_be16(row);
    const uint32_t y_long = nat_ram_r32(ram, obj + 0x24u) + nat_ram_r32(ram, obj + 0x44u);
    uint16_t y = (uint16_t)(y_long >> 16);
    cycles += 12u + 14u + 8u + 16u + 18u + 4u + 12u;
    if ((nat_ram_r16(ram, obj + 0x44u) & 0x8000u) == 0u) {
        /* Moving down: not past the bottom. */
        cycles += 8u + 4u;
        if (s16(y) < s16(bottom)) {
            cycles += 10u;
        } else {
            y = bottom;
            cycles += 8u + 4u + 10u;
        }
    } else {
        /* Moving up: not above the row's top, or its +$2 past a slanted edge. */
        cycles += 10u + 10u;
        const uint16_t x_now = nat_ram_r16(ram, obj + 0x20u);
        if ((d6 & 0x01u) != 0u) {
            d6 = nat_be16(row + 4u);
            cycles += 10u + 14u + 12u;
            if (s16(d6) > s16(x_now)) {
                cycles += 10u;
            } else {
                d1 = nat_be16(row + 2u);
                cycles += 8u + 14u;
            }
        } else if (cycles += 8u + 10u, (d6 & 0x02u) != 0u) {
            d6 = nat_be16(row + 0x0Au);
            cycles += 8u + 14u + 12u;
            if (s16(d6) > s16(x_now)) {
                cycles += 10u;
            } else {
                d1 = nat_be16(row + 2u);
                cycles += 8u + 14u + 10u;
            }
        } else {
            cycles += 10u;
        }
        cycles += 4u;
        if (on_edge != 0u) {
            y = nat_ram_r16(ram, obj + 0x24u);
            cycles += 8u + 12u;
        } else {
            cycles += 10u;
        }
        cycles += 4u;
        if (s16(y) > s16(d1)) {
            cycles += 10u;
        } else {
            y = d1;
            cycles += 8u + 4u;
        }
    }
    const uint32_t new_y = ((uint32_t)y << 16) | (y_long & 0xFFFFu);
    nat_ram_w32(ram, obj + 0x24u, new_y);
    const uint32_t offset_y = nat_ram_r32(ram, obj + 0x5Eu);
    const uint32_t screen_y = new_y + offset_y;
    nat_ram_w32(ram, obj + 0x06u, screen_y);
    nat_ram_w32(ram, obj + 0x44u, 0u);
    cycles += 4u + 16u + 18u + 16u + 24u;

    cpu->d[0] = screen_y;
    cpu->d[1] = nat_with_w(cpu->d[1], d1);
    cpu->d[2] = nat_with_w(cpu->d[2], bottom);
    cpu->d[3] = nat_with_b(cpu->d[3], on_edge);
    if (d4_set) cpu->d[4] = nat_with_w(cpu->d[4], d4);
    cpu->d[5] = nat_with_b(cpu->d[5], clamped);
    cpu->d[6] = nat_with_w(cpu->d[6], d6);
    cpu->d[7] = nat_with_w(cpu->d[7], d7);
    cpu->a[0] = list;
    nat_set_ccr(cpu, NAT_Z | (screen_y < new_y ? NAT_X : 0u));
    return cycles;
}
