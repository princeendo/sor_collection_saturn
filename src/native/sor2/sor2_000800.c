/*
 * $000800: one player's button timers, and $0007C8, which runs it for
 * both players (EXP-0045).
 *
 * $0007C8: calls $00089E (68000 code), copies the two pads' held buttons
 * ($FFFC08, $FFFC0A) to $FFFC6E and $FFFC70, and unless the game is paused
 * ($FFFC3F) runs $000800 with A0 = $FFFC60, D0.B = the first pad's new
 * presses ($FFFC09), A1 = $FFFC6E, A2 = the first player ($FFEF00), then
 * (falling into it) with D0.B = $FFFC0B, A1 = $FFFC70, A2 = $FFF000; A0
 * goes on from where the first left it.
 *
 * $000800, A0 the player's two timer bytes, A1 its button bytes, A2 its
 * object, D0.B its new presses:
 *  - the timer at (A0) counts down to zero; A0 moves on by one;
 *  - bit 6 of 1(A1) is cleared;
 *  - the word +$AE of the object counts down while positive, else bit 4
 *    of +$48 is cleared; a new press of bit 2 or 3 sets +$AE to $10;
 *  - with bit 4 of (A1) clear (button released): +$58 below $3C, the
 *    timer at 1(A0) counts down, and when it goes negative +$59 is
 *    cleared; then +$58 is cleared. With bit 4 set (held): unless bits 5-6
 *    of 1(A1) are set, +$58 counts up to $3C, and +$59 is cleared.
 * (A hold counter for a charged move; the names are guesses from use.)
 *
 * Paths that never ran on the route, or ran too rarely for the replay to
 * check them (a new press of bit 6, a nonzero second timer byte, +$AE
 * nonzero at a new press: once, +$58 at $3C on release: 36 times, bits 5-6
 * of 1(A1) while held), run as 68000 code from where they start
 * (nat_tail); the routine has nothing of its own on the stack.
 *
 * Registers left as the original leaves them: D1 = 6, or D0.B & $0C
 * after it; A0 one past the timer; D0.B from 1(A1) & $60 when held.
 * $0007C8 also leaves A1, A2 and D0 as set for the second player.
 *
 * Condition codes: as the original's last instructions leave them on each
 * path (computed at each flag-writing step).
 *
 * Cycles: the original's instruction times summed per path.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PADS = 0xFFFFFC08u,
    HELD_COPY = 0xFFFFFC6Eu,
    PAUSED = 0xFFFFFC3Fu,
    TIMERS = 0xFFFFFC60u,
    PLAYER_1 = 0xFFFFEF00u,
    PLAYER_2 = 0xFFFFF000u,
    BEFORE = 0x0000089Eu, /* 68000 code */
    NEW_PRESS_6 = 0x0000080Cu,
    SECOND_TIMER = 0x00000814u,
    PRESS_WHILE_COUNTING = 0x00000840u,
    RELEASED_AT_LIMIT = 0x0000085Eu,
    HELD_WITH_5_6 = 0x0000087Cu,
    BUTTON_STATE = 0x00000850u, /* SOR2_FORCE: the rest from here */
};

static inline unsigned move_ccr(unsigned ccr, unsigned nz) {
    return (ccr & NAT_X) | nz;
}
static inline unsigned btst(unsigned ccr, bool set) {
    return (ccr & ~NAT_Z) | (set ? 0u : NAT_Z);
}
static inline unsigned cmp8(uint8_t a, uint8_t b) {
    return nat_ccr_sub8(a, b) & ~NAT_X;
}
static inline unsigned add8(uint8_t a, uint8_t b) {
    const uint8_t r = (uint8_t)(a + b);
    const unsigned c = ((unsigned)a + b > 0xFFu) ? (NAT_C | NAT_X) : 0u;
    return nat_ccr_nz8(r) | (((~(a ^ b) & (a ^ r)) & 0x80u) ? NAT_V : 0u) | c;
}

/* The rest of $000800 as 68000 code from `pc`; `cycles` so far. */
static uint32_t rest_from(m68k_t *cpu, uint32_t pc, uint32_t cycles, unsigned ccr) {
    nat_set_ccr(cpu, ccr);
    nat_tail(cpu, pc, &cycles); /* its RTS is the caller's to charge */
    return cpu->faulted ? 0u : cycles;
}

/* $000800 for the player in the registers; the RTS excluded. */
static uint32_t player_buttons(m68k_t *cpu) {
    uint32_t timer = cpu->a[0];
    const uint32_t buttons = cpu->a[1];
    const uint32_t obj = cpu->a[2];
    const uint8_t pressed = (uint8_t)cpu->d[0];
    cpu->d[1] = 6u;
    uint32_t cycles = 4u + 12u;
    const uint8_t t = nat_r8(cpu, timer);
    nat_w8(cpu, timer, (uint8_t)(t - 1u));
    unsigned ccr = nat_ccr_sub8(t, 1u);
    if ((ccr & NAT_N) != 0u) {
        nat_w8(cpu, timer, 0u);
        ccr = move_ccr(ccr, NAT_Z);
        cycles += 8u + 12u;
    } else {
        cycles += 10u;
    }
    ccr = btst(ccr, (pressed & 0x40u) != 0u);
    cycles += 6u;
    if ((pressed & 0x40u) != 0u) {
        return rest_from(cpu, NEW_PRESS_6, cycles + 8u, ccr);
    }
    cycles += 10u + 8u;
    const uint8_t second = nat_r8(cpu, timer);
    timer++;
    cpu->a[0] = timer;
    ccr = move_ccr(ccr, nat_ccr_nz8(second));
    if (second != 0u) {
        return rest_from(cpu, SECOND_TIMER, cycles + 8u, ccr);
    }
    cycles += 10u + 16u;
    const uint8_t keys = nat_r8(cpu, buttons + 1u);
    nat_w8(cpu, buttons + 1u, (uint8_t)(keys & ~0x40u));
    ccr = btst(ccr, (keys & 0x40u) != 0u);
    const uint16_t counting = nat_r16(cpu, obj + 0xAEu);
    ccr = move_ccr(ccr, nat_ccr_nz16(counting));
    cycles += 12u;
    if ((int16_t)counting > 0) {
        nat_w16(cpu, obj + 0xAEu, (uint16_t)(counting - 1u));
        ccr = nat_ccr_sub16(counting, 1u);
        cycles += 8u + 16u + 10u;
    } else {
        const uint8_t flags = nat_r8(cpu, obj + 0x48u);
        nat_w8(cpu, obj + 0x48u, (uint8_t)(flags & ~0x10u));
        ccr = btst(ccr, (flags & 0x10u) != 0u);
        cycles += 10u + 20u;
    }
    const uint8_t charge_keys = (uint8_t)(pressed & 0x0Cu);
    cpu->d[1] = nat_with_b(cpu->d[1], charge_keys);
    ccr = move_ccr(ccr, nat_ccr_nz8(charge_keys));
    cycles += 4u + 8u;
    if (charge_keys == 0u) {
        cycles += 10u;
    } else {
        const uint16_t again = nat_r16(cpu, obj + 0xAEu);
        ccr = move_ccr(ccr, nat_ccr_nz16(again));
        cycles += 8u + 12u;
        if (again != 0u) {
            return rest_from(cpu, PRESS_WHILE_COUNTING, cycles + 8u, ccr);
        }
        nat_w16(cpu, obj + 0xAEu, 0x0010u);
        ccr = move_ccr(ccr, 0u);
        cycles += 10u + 16u;
    }
    if (SOR2_FORCE) {
        return rest_from(cpu, BUTTON_STATE, cycles, ccr);
    }
    const bool held = (nat_r8(cpu, buttons) & 0x10u) != 0u;
    ccr = btst(ccr, held);
    cycles += 12u;
    const uint8_t hold = nat_r8(cpu, obj + 0x58u);
    if (held) {
        const uint8_t other = (uint8_t)(nat_r8(cpu, buttons + 1u) & 0x60u);
        cpu->d[0] = nat_with_b(cpu->d[0], other);
        ccr = move_ccr(ccr, nat_ccr_nz8(other));
        cycles += 10u + 12u + 8u;
        if (other != 0u) {
            return rest_from(cpu, HELD_WITH_5_6, cycles + 10u, ccr);
        }
        const uint8_t hold_now = nat_r8(cpu, obj + 0x58u);
        ccr = (ccr & NAT_X) | cmp8(hold_now, 0x3Cu);
        cycles += 8u + 16u;
        if (hold_now < 0x3Cu) {
            nat_w8(cpu, obj + 0x58u, (uint8_t)(hold_now + 1u));
            ccr = add8(hold_now, 1u);
            cycles += 8u + 16u;
        } else {
            cycles += 10u;
        }
        nat_w8(cpu, obj + 0x59u, 0u);
        nat_set_ccr(cpu, ccr);
        return cycles + 16u;
    }
    ccr = (ccr & NAT_X) | cmp8(hold, 0x3Cu);
    cycles += 8u + 16u;
    if (hold >= 0x3Cu) {
        return rest_from(cpu, RELEASED_AT_LIMIT, cycles + 8u, ccr);
    }
    cycles += 10u + 16u;
    const uint8_t t2 = nat_r8(cpu, timer + 1u);
    nat_w8(cpu, timer + 1u, (uint8_t)(t2 - 1u));
    ccr = nat_ccr_sub8(t2, 1u);
    if ((ccr & NAT_N) != 0u) {
        nat_w8(cpu, obj + 0x59u, 0u);
        cycles += 8u + 16u;
    } else {
        cycles += 10u;
    }
    nat_w8(cpu, obj + 0x58u, 0u);
    nat_set_ccr(cpu, ccr);
    return cycles + 16u;
}

uint32_t sor2_000800_button_timers(m68k_t *cpu) {
    return player_buttons(cpu);
}

uint32_t sor2_0007c8_player_buttons(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    cpu->a[7] = sp - 4u; /* the original's frame: its return address slot */
    uint32_t cycles = 18u;
    nat_call(cpu, BEFORE, &cycles);
    if (cpu->faulted) return 0u;
    nat_w16(cpu, HELD_COPY, nat_r16(cpu, PADS));
    nat_w16(cpu, HELD_COPY + 2u, nat_r16(cpu, PADS + 2u));
    const uint8_t paused = nat_r8(cpu, PAUSED);
    cycles += 20u + 20u + 12u;
    if (paused != 0u) {
        cpu->a[7] = sp;
        nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz8(paused));
        return cycles + 8u;
    }
    cpu->a[0] = TIMERS;
    cpu->d[0] = nat_with_b(cpu->d[0], nat_r8(cpu, PADS + 1u));
    cpu->a[1] = HELD_COPY;
    cpu->a[2] = PLAYER_1;
    cycles += 10u + 8u + 12u + 8u + 8u + 18u;
    nat_spend(cpu, cycles); /* before it, in case it runs 68000 code */
    cycles = player_buttons(cpu) + 16u;
    cpu->a[7] = sp;
    if (cpu->faulted) return 0u;
    cpu->d[0] = nat_with_b(cpu->d[0], nat_r8(cpu, PADS + 3u));
    cpu->a[1] = HELD_COPY + 2u;
    cpu->a[2] = PLAYER_2;
    cycles += 12u + 8u + 8u;
    return cycles + player_buttons(cpu);
}
