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
 * Leaves: D1-D3, D7, A0, A6, A7 unchanged.
 * Scratch: D0, D4-D6, A1-A5 (the caller reloads all of them).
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

    for (uint32_t i = 0u; i + 1u < ENTRIES; i++) {
        cycles += 12u;
        for (uint32_t j = i + 1u; j < ENTRIES; j++) {
            if (!in_use(ram, order[i])) {
                cycles += 32u; /* ends this position's pass */
                break;
            }
            if (!in_use(ram, order[j])) {
                cycles += 74u;
            } else if (depth(ram, order[i]) < depth(ram, order[j])) {
                cycles += 110u;
            } else {
                const uint16_t swap = order[i];
                order[i] = order[j];
                order[j] = swap;
                cycles += 136u;
            }
            cycles += 8u + (j + 1u == ENTRIES ? 14u : 10u);
        }
        cycles += 8u + (i + 2u == ENTRIES ? 14u : 10u);
    }
    for (uint32_t i = 0u; i < ENTRIES; i++) {
        nat_ram_w16(ram, DRAW_ORDER + 2u * i, order[i]);
    }
    return cycles;
}
