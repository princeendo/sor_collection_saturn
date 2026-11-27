/*
 * $013DAA: an enemy's state handler while it walks toward or around its
 * target (task 12, EXP-0051). Reached from $00DD8A's handler tables
 * (JSR (A0)) with A2 the enemy (one of the six at $FFF100); the most
 * frequent enemy handler on the route.
 *
 * The original:
 *  - for set +$0C = 8 with bit 0 of +$32 set it changes state and goes to
 *    $0141E2 (never on the route);
 *  - $00541A and $00552C (hit, held: their taken paths drop this
 *    handler's return address), then $00F342 picks a target (strict);
 *  - with a target: $00F06A (face it); when D0.W is below $18 the BSRs at
 *    $013DE4 ($00F1E8, $00F234); then the substate +$CE selects code by
 *    the word offsets at $013DFA (JMP (A1));
 *  - without one ($013E10): $00F234 picks again (none: $013E3E), $00F06A,
 *    +$D0 = 2 and $00F5B2 with D0.W = $60 for a direction;
 *  - the substates: 0 turn (+$0E keeps bit 0); 1 check; 2, 5, 6 a
 *    direction from $00F496 (5: reversed, BCHG #2,D0; 6: + the base
 *    +$D4); 3 a
 *    distance from $00F5B2 with D0.W = +$D4; 4 a step direction from
 *    $00F520 with D0.W = +$D4; 8 a range check. The direction goes to
 *    +$D2. The check ($013EC4): when the target's +$49 bit 7 is set, D3.W
 *    is at most 7 and D2.W at most $2C, the enemy decides anew
 *    ($013FE2);
 *  - then $00EFA0 walks one step with D3.W = 2, and the walk counter +$D0
 *    counts down; below zero the enemy decides anew ($013FE2).
 * All the routines it calls are native and are called as C.
 *
 * Hand-overs:
 *  - at entry, before anything changes (nat_decline): set 8 with +$32 bit
 *    0; +$49 bit 2 ($00541A taken) or bits 4-5 ($00552C taken);
 *  - later, the rest as 68000 code from the instruction where the
 *    original's way leaves the code written here (nat_resume; registers,
 *    condition codes and stack as the original has them there): $013DE0
 *    (D0.W below $18), $013E14 ($00F234 finds no target), the substate
 *    target for 7, 9, 10 and any other (JMP (A1)), $013EDC (+$32 bit 0 in
 *    the check), $013EEA, $013EFE, $013F06 (deciding anew), $013E6A (the
 *    walk counter below zero), $013F0E (substate 8's counter below zero).
 *  With SOR2_FORCE (replay check) it also resumes, by the frame counter
 *  $FFFC11, at $013DE0, at the substate target, or at $013E6A.
 *
 * Stack: nothing of its own below its return address slot (A7 - 4 at the
 * hook); the routines it calls run at the original's depth.
 *
 * Registers left as the original leaves them: D0, A1 (the substate
 * target), D3.W = 2 after a step, and what the called routines leave.
 *
 * Condition codes: from SUBQ.W #1,+$D0 (the last instruction before RTS).
 *
 * Cycles: the original's instruction times summed per path, callees
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x00013DAAu,
    FRAME = 0xFFFFFC11u,
    SUBSTATES = 0x00013DFAu,
    NEAR_TARGET = 0x00013DE0u,   /* BCC.W: D0.W below $18 takes $013DE4 */
    NO_TARGET = 0x00013E14u,     /* BCS.W after $00F234 */
    CHECK_BTST = 0x00013EDCu,    /* BEQ after BTST #0,+$32 in the check */
    CHECK_DECIDE = 0x00013EEAu,  /* BLS.W to $013FE2 */
    RANGE_D3 = 0x00013EFEu,      /* substate 8: BHI.W to $013FE2 */
    RANGE_D2 = 0x00013F06u,      /* substate 8: BHI.W to $013FE2 */
    RANGE_COUNT = 0x00013F0Eu,   /* substate 8: BPL.W */
    COUNT_BMI = 0x00013E6Au,     /* BMI.W to $013FE2 */
    TURN = 0x00013E5Au,
    CHECK = 0x00013EC4u,
    AIM = 0x00013EBAu,
    DISTANCE = 0x00013E80u,
    STEP = 0x00013E70u,
    AIM_BIT2 = 0x00013E96u,
    AIM_BASE = 0x00013EA8u,
    RANGE = 0x00013EFAu,
};

typedef uint32_t (*callee_fn)(m68k_t *);

/* A BSR (18) or JSR abs.L (20) to a native routine, called as C: the time
 * so far passes to the bus first; *cycles then holds its body and RTS. */
static void call(m68k_t *cpu, callee_fn fn, uint32_t call_cycles, uint32_t *cycles) {
    nat_spend(cpu, *cycles + call_cycles);
    *cycles = fn(cpu) + 16u;
}

static bool carry(const m68k_t *cpu) {
    return (nat_ccr(cpu) & NAT_C) != 0u;
}

static unsigned x_of(const m68k_t *cpu) {
    return nat_ccr(cpu) & NAT_X;
}

/* The rest as 68000 code from `pc`, CCR `ccr`. */
static uint32_t rest_from(m68k_t *cpu, uint32_t pc, uint32_t sp, unsigned ccr, uint32_t cycles) {
    nat_set_ccr(cpu, ccr);
    nat_resume(cpu, pc, sp, &cycles);
    return cpu->faulted ? 0u : cycles;
}

/* SOR2_FORCE: is hand-over `k` (0-3) forced this call? */
static bool forced(m68k_t *cpu, unsigned k) {
    return SOR2_FORCE && nat_r8(cpu, FRAME) % 4u == k;
}

uint32_t sor2_013daa_enemy_walk(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t obj = cpu->a[2];
    const uint16_t set = nat_r16(cpu, obj + 0x0Cu);
    if ((set == 8u && (nat_r8(cpu, obj + 0x32u) & 1u) != 0u) || (nat_r8(cpu, obj + 0x49u) & 0x34u) != 0u) {
        return nat_decline(cpu, ENTRY);
    }
    unsigned ccr = x_of(cpu) | nat_ccr_cmp16(set, 8u);
    uint32_t cycles = 16u; /* CMPI.W */
    if (set == 8u) {
        ccr |= NAT_Z;                 /* BTST #0,+$32: clear */
        cycles += 8u + 16u + 10u;     /* BNE, BTST, BEQ */
    } else {
        cycles += 10u;                /* BNE */
    }
    cpu->a[7] = sp - 4u; /* our return address slot */
    nat_set_ccr(cpu, ccr);
    call(cpu, sor2_00541a_hit_check, 20u, &cycles);
    if (cpu->faulted) return 0u;
    call(cpu, sor2_00552c_grab_check, 20u, &cycles);
    if (cpu->faulted) return 0u;
    call(cpu, sor2_00f342_pick_target_strict, 18u, &cycles);
    if (cpu->faulted) return 0u;

    uint32_t to; /* where the walk goes on: TURN, CHECK, the step (0) or the counter (1) */
    enum { WALK = 0u, COUNT = 1u };
    if (carry(cpu)) {
        /* $013E10: no target, pick again */
        cycles += 10u;
        call(cpu, sor2_00f234_pick_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        if (carry(cpu)) return rest_from(cpu, NO_TARGET, sp, nat_ccr(cpu), cycles);
        cycles += 12u;
        call(cpu, sor2_00f06a_face_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        nat_w16(cpu, obj + 0xD0u, 2u);
        cpu->d[0] = nat_with_w(cpu->d[0], 0x60u);
        nat_set_ccr(cpu, x_of(cpu)); /* MOVE.W #$60,D0 */
        cycles += 16u + 8u;
        call(cpu, sor2_00f5b2_keep_distance, 18u, &cycles);
        if (cpu->faulted) return 0u;
        const uint16_t dist = nat_dw(cpu, 0u);
        if (carry(cpu)) {
            cycles += 10u;
            to = TURN;
        } else if ((dist & 0x8000u) != 0u) {
            nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dist));
            cycles += 8u + 4u + 10u;
            to = TURN;
        } else {
            nat_w16(cpu, obj + 0xD2u, dist);
            nat_w16(cpu, obj + 0xD6u, 0x0Cu);
            nat_set_ccr(cpu, x_of(cpu)); /* MOVE.W #$C: N Z clear */
            cycles += 8u + 4u + 8u + 12u + 16u + 10u;
            to = WALK;
        }
    } else {
        cycles += 12u;
        call(cpu, sor2_00f06a_face_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        const uint16_t d0 = nat_dw(cpu, 0u);
        ccr = x_of(cpu) | nat_ccr_cmp16(d0, 0x18u);
        cycles += 8u; /* CMPI.W */
        if (d0 < 0x18u || forced(cpu, 0u)) return rest_from(cpu, NEAR_TARGET, sp, ccr, cycles);
        cycles += 10u; /* BCC.W */
        /* the substate: JMP through the word offsets at $013DFA */
        const uint16_t sub = nat_r16(cpu, obj + 0xCEu);
        const uint16_t sub2 = (uint16_t)(sub * 2u);
        cpu->d[0] = nat_with_w(cpu->d[0], sub2);
        ccr = nat_ccr_add16(sub, sub);
        uint32_t target = SUBSTATES + nat_sx16(sub2);
        target = (target + nat_sx16(nat_r16(cpu, target))) & NAT_ADDR_MASK;
        cpu->a[1] = target;
        cycles += 12u + 4u + 12u + 12u + 8u;
        nat_set_ccr(cpu, ccr);
        if (forced(cpu, 1u)) return rest_from(cpu, target, sp, ccr, cycles);
        switch (target) {
        case TURN:
            to = TURN;
            break;
        case CHECK:
            to = CHECK;
            break;
        case STEP: {
            const uint16_t base = nat_r16(cpu, obj + 0xD4u);
            cpu->d[0] = nat_with_w(cpu->d[0], base);
            nat_set_ccr(cpu, (ccr & NAT_X) | nat_ccr_nz16(base));
            cycles += 12u;
            call(cpu, sor2_00f520_step_direction, 18u, &cycles);
            if (cpu->faulted) return 0u;
            const uint16_t dir = nat_dw(cpu, 0u);
            nat_w16(cpu, obj + 0xD2u, dir);
            nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dir));
            cycles += 12u + 10u;
            to = CHECK;
            break;
        }
        case DISTANCE: {
            const uint16_t base = nat_r16(cpu, obj + 0xD4u);
            cpu->d[0] = nat_with_w(cpu->d[0], base);
            nat_set_ccr(cpu, (ccr & NAT_X) | nat_ccr_nz16(base));
            cycles += 12u;
            call(cpu, sor2_00f5b2_keep_distance, 18u, &cycles);
            if (cpu->faulted) return 0u;
            const uint16_t dist = nat_dw(cpu, 0u);
            if (carry(cpu)) {
                cycles += 10u;
                to = TURN;
            } else {
                nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dist));
                cycles += 8u + 4u;
                if ((dist & 0x8000u) != 0u) {
                    cycles += 10u;
                    to = TURN;
                } else {
                    nat_w16(cpu, obj + 0xD2u, dist);
                    cycles += 8u + 12u + 10u;
                    to = CHECK;
                }
            }
            break;
        }
        case AIM:
        case AIM_BIT2:
        case AIM_BASE: {
            call(cpu, sor2_00f496_direction8, 18u, &cycles);
            if (cpu->faulted) return 0u;
            if (carry(cpu)) {
                cycles += 10u;
                to = TURN;
                break;
            }
            cycles += 8u;
            uint16_t dir = nat_dw(cpu, 0u);
            if (target == AIM_BASE) {
                const uint16_t base = nat_r16(cpu, obj + 0xD4u);
                const unsigned x = nat_ccr_add16(dir, base) & NAT_X;
                dir = (uint16_t)(dir + base);
                cpu->d[0] = nat_with_w(cpu->d[0], dir);
                nat_set_ccr(cpu, x | nat_ccr_nz16(dir));
                cycles += 12u;
            } else {
                if (target == AIM_BIT2) {
                    dir ^= 4u; /* BCHG #2,D0: the opposite direction (MOVE.W sets the flags after) */
                    cpu->d[0] ^= 4u;
                    cycles += 10u;
                }
                nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dir));
            }
            nat_w16(cpu, obj + 0xD2u, dir);
            cycles += 12u;
            if (target == AIM) {
                to = CHECK;
            } else {
                cycles += 10u; /* BRA */
                to = WALK;
            }
            break;
        }
        case RANGE: {
            const uint16_t d3 = nat_dw(cpu, 3u);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(d3, 7u);
            cycles += 8u;
            if (d3 > 7u) return rest_from(cpu, RANGE_D3, sp, ccr, cycles);
            const uint16_t d2 = nat_dw(cpu, 2u);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(d2, 0x2Cu);
            cycles += 12u + 8u;
            if (d2 > 0x2Cu) return rest_from(cpu, RANGE_D2, sp, ccr, cycles);
            const uint16_t count = nat_r16(cpu, obj + 0xD0u);
            const uint16_t left = (uint16_t)(count - 1u);
            nat_w16(cpu, obj + 0xD0u, left);
            ccr = nat_ccr_sub16(count, 1u);
            cycles += 12u + 16u;
            if ((left & 0x8000u) != 0u) return rest_from(cpu, RANGE_COUNT, sp, ccr, cycles);
            nat_set_ccr(cpu, ccr);
            cpu->a[7] = sp;
            return cycles + 10u; /* BPL.W; then RTS */
        }
        default:
            return rest_from(cpu, target, sp, ccr, cycles);
        }
    }

    if (to == TURN) {
        /* $013E5A: ANDI.W #1,+$0E; ORI.W #0,+$0E */
        const uint16_t facing = (uint16_t)(nat_r16(cpu, obj + 0x0Eu) & 1u);
        nat_w16(cpu, obj + 0x0Eu, facing);
        nat_w16(cpu, obj + 0x0Eu, facing);
        nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(facing));
        cycles += 20u + 20u;
        to = COUNT;
    } else if (to == CHECK) {
        /* $013EC4: decide anew when the target is attacking and near */
        const uint8_t target_flags = nat_r8(cpu, cpu->a[0] + 0x49u);
        ccr = (nat_ccr(cpu) & ~NAT_Z) | ((target_flags & 0x80u) == 0u ? NAT_Z : 0u);
        cycles += 16u;
        if ((target_flags & 0x80u) == 0u) {
            nat_set_ccr(cpu, ccr);
            cycles += 10u;
        } else {
            const uint16_t d3 = nat_dw(cpu, 3u);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(d3, 7u);
            cycles += 12u + 8u;
            if (d3 > 7u) {
                nat_set_ccr(cpu, ccr);
                cycles += 10u;
            } else {
                cycles += 12u + 16u; /* BHI.W, BTST #0,+$32 */
                if ((nat_r8(cpu, obj + 0x32u) & 1u) != 0u) {
                    return rest_from(cpu, CHECK_BTST, sp, ccr & ~NAT_Z, cycles);
                }
                const uint16_t d2 = nat_dw(cpu, 2u);
                ccr = (ccr & NAT_X) | nat_ccr_cmp16(d2, 0x2Cu);
                cycles += 10u + 8u; /* BEQ, CMPI.W */
                if (d2 <= 0x2Cu) return rest_from(cpu, CHECK_DECIDE, sp, ccr, cycles);
                nat_set_ccr(cpu, ccr);
                cycles += 12u;
            }
        }
        to = WALK;
    }
    if (to == WALK) {
        /* $013EEE: MOVE.W #2,D3; BSR $00EFA0; BRA */
        cpu->d[3] = nat_with_w(cpu->d[3], 2u);
        nat_set_ccr(cpu, x_of(cpu));
        cycles += 8u;
        call(cpu, sor2_00efa0_walk_step, 18u, &cycles);
        if (cpu->faulted) return 0u;
        cycles += 10u;
    }
    /* $013E66: SUBQ.W #1,+$D0; BMI.W $013FE2; RTS */
    const uint16_t count = nat_r16(cpu, obj + 0xD0u);
    const uint16_t left = (uint16_t)(count - 1u);
    nat_w16(cpu, obj + 0xD0u, left);
    ccr = nat_ccr_sub16(count, 1u);
    cycles += 16u;
    if ((left & 0x8000u) != 0u || forced(cpu, 2u)) return rest_from(cpu, COUNT_BMI, sp, ccr, cycles);
    nat_set_ccr(cpu, ccr);
    cpu->a[7] = sp;
    return cycles + 12u; /* BMI.W not taken */
}
