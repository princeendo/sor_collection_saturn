/*
 * $021F6A: sort the draw order of the fourteen large objects (EXP-0043).
 *
 * Input: none. Rebuilds the list of 14 words at $FFFCE0: the offsets from
 * $FFEF00 + $24 to the six $80-byte objects at $FFF700 ($0824, $08A4, ...)
 * and then the eight $100-byte objects at $FFEF00 ($0024, $0124, ...). Each
 * entry, added to $FFEF00, addresses the object's word at +$24 (its depth,
 * the Y of its second position); the object is in use when its word at +0
 * is nonzero.
 *
 * The list is then sorted by a selection pass: for each position i, every
 * later position j whose object is in use is compared, and the two entries
 * are exchanged when depth(i) >= depth(j) (unsigned). An unused object at
 * position i ends that position's pass at once; an unused object at j is
 * skipped. 020BDC draws the list from the end, so the nearest objects
 * (largest depth) go to the sprite buffer first. Equal depths are exchanged
 * too, which is what the original does.
 *
 * Registers left as the original leaves them: A5 = $FFFFEF00, A3 =
 * $FFFFFCFA, D4.W = D5.W = $FFFF, and A4, D6.W, A1, A2, D0.W as the last
 * comparison left them (A2 = $FFFFFCFC if no pair was ever compared).
 *
 * Condition codes: as the original leaves them (the last TST, CMP or MOVE
 * of the last comparison; X clear from the list's last ADDI).
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    DRAW_ORDER = 0xFCE0u,
    ENTRIES = 14u,
    OBJECTS = 0xEF00u,
};

/* Whether the object an entry addresses is in use, and its depth. */
static bool in_use(const uint8_t *ram, uint16_t entry) {
    return nat_ram_r16(ram, OBJECTS + nat_sx16(entry) - 0x24u) != 0u;
}
static uint16_t depth(const uint8_t *ram, uint16_t entry) {
    return nat_ram_r16(ram, OBJECTS + nat_sx16(entry));
}

uint32_t sor2_021f6a_sort_draw_order(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    if (ram == 0) {
        return nat_fault(cpu);
    }
    /* The list is sorted here and stored once: nothing else reads it meanwhile. */
    uint16_t order[ENTRIES];
    for (uint32_t i = 0u; i < 6u; i++) {
        order[i] = (uint16_t)(0x0824u + 0x80u * i);
    }
    for (uint32_t i = 0u; i < 8u; i++) {
        order[6u + i] = (uint16_t)(0x0024u + 0x100u * i);
    }
    uint32_t cycles = 432u;
    /* The registers the original leaves: see above. */
    const uint32_t objects = 0xFFFF0000u | OBJECTS;
    uint16_t d0 = 0x0824u;
    uint16_t d6 = (uint16_t)cpu->d[6];
    uint32_t a1 = cpu->a[1];
    uint32_t a2 = 0xFFFF0000u | (DRAW_ORDER + 2u * ENTRIES);
    uint32_t a4 = cpu->a[4];
    unsigned ccr = 0u; /* of the last TST, CMP or MOVE; X = 0 from the last ADDI */

    for (uint32_t i = 0u; i + 1u < ENTRIES; i++) {
        cycles += 12u;
        d6 = (uint16_t)(ENTRIES - 2u - i);
        a4 = 0xFFFF0000u | (DRAW_ORDER + 2u * (i + 1u));
        for (uint32_t j = i + 1u; j < ENTRIES; j++) {
            d0 = order[i];
            if (!in_use(ram, d0)) {
                ccr = NAT_Z;
                cycles += 32u; /* ends this position's pass */
                break;
            }
            a1 = objects + nat_sx16(d0);
            d0 = order[j];
            if (!in_use(ram, d0)) {
                ccr = NAT_Z;
                cycles += 74u;
            } else {
                a2 = objects + nat_sx16(d0);
                d0 = depth(ram, order[i]);
                ccr = nat_ccr_cmp16(d0, depth(ram, order[j]));
                if (d0 < depth(ram, order[j])) {
                    cycles += 110u;
                } else {
                    d0 = order[i];
                    order[i] = order[j];
                    order[j] = d0;
                    ccr = nat_ccr_nz16(d0);
                    cycles += 136u;
                }
            }
            a4 += 2u;
            d6 = (uint16_t)(d6 - 1u);
            cycles += 8u + (j + 1u == ENTRIES ? 14u : 10u);
        }
        cycles += 8u + (i + 2u == ENTRIES ? 14u : 10u);
    }
    for (uint32_t i = 0u; i < ENTRIES; i++) {
        nat_ram_w16(ram, DRAW_ORDER + 2u * i, order[i]);
    }
    cpu->d[0] = nat_with_w(cpu->d[0], d0);
    cpu->d[4] = nat_with_w(cpu->d[4], 0xFFFFu);
    cpu->d[5] = nat_with_w(cpu->d[5], 0xFFFFu);
    cpu->d[6] = nat_with_w(cpu->d[6], d6);
    cpu->a[1] = a1;
    cpu->a[2] = a2;
    cpu->a[3] = 0xFFFF0000u | (DRAW_ORDER + 2u * (ENTRIES - 1u));
    cpu->a[4] = a4;
    cpu->a[5] = objects;
    nat_set_ccr(cpu, ccr);
    return cycles;
}
