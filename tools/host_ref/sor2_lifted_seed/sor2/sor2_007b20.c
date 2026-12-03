/*
 * $007B20: a per-frame timer and the animation of the small objects of
 * type $6C (EXP-0046).
 *
 * No input register. While the byte timer at $FFFC4C is nonzero, the word
 * at $FFFC4E takes a value from a table beside the code ($007B44, indexed by
 * the timer & $3E) and the timer counts down; each of the 13 small objects
 * at $FFFA60 ($20 bytes apart) whose type +$0C is $6C then requests
 * animation 2 (+$0E keeps its facing bit). Once the timer is zero, $FFFC4E
 * is cleared, and those objects that have shown their animation's last
 * frame (bit 0 of +$1E) request animation 0. What the timer and the type
 * stand for is not established; on EXP-0042's route the timer ran for 31
 * frames and no object of type $6C appeared.
 *
 * The type $6C paths were checked by replay with objects' types, flags and
 * the timer changed in the captures (EXP-0046).
 *
 * Registers left as the original leaves them: D0.W = $FFFF (the loop
 * counter), A2 = $FFFFFC00 (past the last object).
 *
 * Condition codes: from the last object's tests: the CMPI of its type, or
 * the BTST, or the ORI of its +$0E; X from the timer's SUBQ (clear, as the
 * timer was nonzero) or as on entry.
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00007B20u,
    TIMER = 0xFC4Cu,
    TIMER_VALUE = 0xFC4Eu,
    TIMER_TABLE = 0x00007B44u, /* in the cartridge, beside the code */
    OBJECTS = 0xFFFFFA60u,
    OBJECT_COUNT = 13u,
    OBJECT_SIZE = 0x20u,
    TYPE = 0x6Cu,
};

uint32_t sor2_007b20_type6c_timer(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    if (ram == 0) {
        return nat_decline(cpu, ENTRY);
    }
    const uint8_t timer = nat_ram_r8(ram, TIMER);
    unsigned x = nat_ccr(cpu) & NAT_X;
    uint32_t cycles = 12u + 8u + 8u; /* TST.B, and before the loop LEA, MOVE.W #$C */
    const bool running = timer != 0u;
    if (running) {
        const uint16_t index = (uint16_t)(timer & 0x3Eu);
        nat_ram_w16(ram, TIMER_VALUE, nat_r16(cpu, TIMER_TABLE + index));
        nat_ram_w8(ram, TIMER, (uint8_t)(timer - 1u));
        x = 0u; /* SUBQ.B #1 of a nonzero byte: no borrow */
        cycles += 8u + 12u + 8u + 22u + 16u + 10u; /* BEQ, MOVE.B, ANDI.W, MOVE.W, SUBQ.B, BRA */
    } else {
        nat_ram_w16(ram, TIMER_VALUE, 0u);
        cycles += 10u + 16u + 10u; /* BEQ, CLR.W, BRA */
    }

    /*
     * Each object costs 44 cycles when its type is not $6C (CMPI.W, BNE
     * taken, LEA, DBF); the last DBF falls through (14, not 10).
     */
    cycles += OBJECT_COUNT * 44u + 4u;
    unsigned ccr = 0u;
    uint32_t obj = OBJECTS;
    for (unsigned i = 0u; i < OBJECT_COUNT; i++, obj += OBJECT_SIZE) {
        const uint16_t type = nat_ram_r16(ram, obj + 0x0Cu);
        if (type != TYPE) {
            ccr = nat_ccr_cmp16(type, TYPE);
            continue;
        }
        if (!running && (nat_ram_r8(ram, obj + 0x1Eu) & 0x01u) == 0u) {
            /* BNE not taken, BTST, BEQ taken. Z from the BTST; N V C stay
             * from the CMPI, which found them equal: clear. */
            ccr = NAT_Z;
            cycles += 24u;
            continue;
        }
        const uint16_t request = (uint16_t)((nat_ram_r16(ram, obj + 0x0Eu) & 1u) | (running ? 2u : 0u));
        nat_ram_w16(ram, obj + 0x0Eu, request);
        ccr = nat_ccr_nz16(request); /* the ORI.W */
        /* BNE not taken, ANDI.W, ORI.W; without the timer also BTST, BEQ */
        cycles += running ? 38u : 62u;
    }

    cpu->d[0] = nat_with_w(cpu->d[0], 0xFFFFu);
    cpu->a[2] = obj;
    nat_set_ccr(cpu, x | ccr);
    return cycles;
}
