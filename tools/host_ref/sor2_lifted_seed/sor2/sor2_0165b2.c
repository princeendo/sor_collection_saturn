/*
 * $0165B2: a second enemy kind's state handler while it walks toward or
 * around its target (task 12, EXP-0051); the same plan as $013DAA with
 * other limits. Reached from $00DD8A's handler tables (JSR (A0)) with A2
 * the enemy (one of the six at $FFF100).
 *
 * The original:
 *  - $00541A and $00552C (hit, held: their taken paths drop this
 *    handler's return address), then $00F342 picks a target (strict);
 *  - with a target: $00F06A (face it), then the substate +$CE selects
 *    code by the word offsets at $0165D8 (D4.W = 2 * +$CE, JMP (A1));
 *  - without one ($0165F6): $00F234 picks again (none: $016628), $00F06A,
 *    +$D0 = 2 and $00F5B2 with D0.W = $78 for a direction;
 *  - the substates: 0 stop (+$0E keeps bit 0, the speeds +$40 and +$44
 *    cleared); 1 check; 2, 6 a direction from $00F496 (6: + the base
 *    +$D4); 3 a distance from $00F5B2 with D0.W = +$D4; 4 a step
 *    direction from $00F520 with D0.W = +$D4; 8 count down; 9 walk. The
 *    direction goes to +$D2. The check ($0166BE): when the target's +$49
 *    bit 7 is set the enemy decides anew ($016722) if D2.W + D3.W is below
 *    $16, or if bit 2 of D1 is set, D3.W at most 6 and D2.W below $A0;
 *  - then $00EFA0 walks one step with D3.W = 4, and the walk counter +$D0
 *    counts down; below zero the enemy decides anew ($016722).
 * All the routines it calls are native and are called as C.
 *
 * Hand-overs:
 *  - at entry, before anything changes (nat_decline): +$49 bit 2
 *    ($00541A taken) or bits 4-5 ($00552C taken);
 *  - later, the rest as 68000 code from the instruction where the
 *    original's way leaves the code written here (nat_resume; registers,
 *    condition codes and stack as the original has them there): $0165FA
 *    ($00F234 finds no target), the substate target for 5, 7 and any
 *    other (JMP (A1)), $0166D0 and $0166E8 (deciding anew), $0166FC
 *    (substate 8's counter below zero), $016664 (the walk counter below
 *    zero).
 *  With SOR2_FORCE (replay check) it also resumes, by the frame counter
 *  $FFFC11, at $0165C2, at the substate target, or at $016664.
 *
 * Stack: nothing of its own below its return address slot (A7 - 4 at the
 * hook); the routines it calls run at the original's depth.
 *
 * Registers left as the original leaves them: D4.W = 2 * +$CE after the
 * dispatch, A1 (the substate target), D0.W = D2.W + D3.W after a check,
 * D3.W = 4 after a step, and what the called routines leave.
 *
 * Condition codes: from SUBQ.W #1,+$D0 (the last instruction before RTS).
 *
 * Cycles: the original's instruction times summed per path, callees
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x000165B2u,
    FRAME = 0xFFFFFC11u,
    SUBSTATES = 0x000165D8u,
    AFTER_PICK = 0x000165C2u,    /* BCS.W after $00F342 */
    NO_TARGET = 0x000165FAu,     /* BCS.W after $00F234 */
    CHECK_SUM = 0x000166D0u,     /* BCS.W to $016722 */
    CHECK_FAR = 0x000166E8u,     /* BCS.W to $016722 */
    RANGE_COUNT = 0x000166FCu,   /* substate 8: BPL.W */
    COUNT_BMI = 0x00016664u,     /* BMI.W to $016722 */
    STOP = 0x00016644u,
    STEP = 0x0001666Au,
    DISTANCE = 0x0001667Au,
    AIM_BASE = 0x000166A2u,
    AIM = 0x000166B4u,
    CHECK = 0x000166BEu,
    WALK_AT = 0x000166ECu,
    RANGE = 0x000166F8u,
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

uint32_t sor2_0165b2_enemy_walk2(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t obj = cpu->a[2];
    if ((nat_r8(cpu, obj + 0x49u) & 0x34u) != 0u) return nat_decline(cpu, ENTRY);
    uint32_t cycles = 0u;
    cpu->a[7] = sp - 4u; /* our return address slot */
    call(cpu, sor2_00541a_hit_check, 20u, &cycles);
    if (cpu->faulted) return 0u;
    call(cpu, sor2_00552c_grab_check, 20u, &cycles);
    if (cpu->faulted) return 0u;
    call(cpu, sor2_00f342_pick_target_strict, 18u, &cycles);
    if (cpu->faulted) return 0u;
    if (forced(cpu, 2u)) return rest_from(cpu, AFTER_PICK, sp, nat_ccr(cpu), cycles);

    enum { TO_STOP, TO_CHECK, TO_WALK, TO_COUNT } to;
    unsigned ccr;
    if (carry(cpu)) {
        /* $0165F6: no target, pick again */
        cycles += 10u;
        call(cpu, sor2_00f234_pick_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        if (carry(cpu)) return rest_from(cpu, NO_TARGET, sp, nat_ccr(cpu), cycles);
        cycles += 12u;
        call(cpu, sor2_00f06a_face_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        nat_w16(cpu, obj + 0xD0u, 2u);
        cpu->d[0] = nat_with_w(cpu->d[0], 0x78u);
        nat_set_ccr(cpu, x_of(cpu)); /* MOVE.W #$78,D0 */
        cycles += 16u + 8u;
        call(cpu, sor2_00f5b2_keep_distance, 18u, &cycles);
        if (cpu->faulted) return 0u;
        const uint16_t dist = nat_dw(cpu, 0u);
        if (carry(cpu)) {
            cycles += 10u;
            to = TO_STOP;
        } else if ((dist & 0x8000u) != 0u) {
            nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dist));
            cycles += 12u + 4u + 10u;
            to = TO_STOP;
        } else {
            nat_w16(cpu, obj + 0xD2u, dist);
            nat_w16(cpu, obj + 0xD6u, 0x0Cu);
            nat_set_ccr(cpu, x_of(cpu)); /* MOVE.W #$C: N Z clear */
            cycles += 12u + 4u + 12u + 12u + 16u + 10u;
            to = TO_WALK;
        }
    } else {
        cycles += 12u;
        call(cpu, sor2_00f06a_face_target, 18u, &cycles);
        if (cpu->faulted) return 0u;
        /* the substate: JMP through the word offsets at $0165D8 */
        const uint16_t sub = nat_r16(cpu, obj + 0xCEu);
        const uint16_t sub2 = (uint16_t)(sub * 2u);
        cpu->d[4] = nat_with_w(cpu->d[4], sub2);
        ccr = nat_ccr_add16(sub, sub);
        uint32_t target = SUBSTATES + nat_sx16(sub2);
        target = (target + nat_sx16(nat_r16(cpu, target))) & NAT_ADDR_MASK;
        cpu->a[1] = target;
        cycles += 12u + 4u + 12u + 12u + 8u;
        nat_set_ccr(cpu, ccr);
        if (forced(cpu, 0u)) return rest_from(cpu, target, sp, ccr, cycles);
        switch (target) {
        case STOP:
            to = TO_STOP;
            break;
        case CHECK:
            to = TO_CHECK;
            break;
        case WALK_AT:
            to = TO_WALK;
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
            to = TO_CHECK;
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
                to = TO_STOP;
            } else {
                nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dist));
                cycles += 8u + 4u;
                if ((dist & 0x8000u) != 0u) {
                    cycles += 10u;
                    to = TO_STOP;
                } else {
                    nat_w16(cpu, obj + 0xD2u, dist);
                    cycles += 8u + 12u + 10u;
                    to = TO_CHECK;
                }
            }
            break;
        }
        case AIM:
        case AIM_BASE: {
            call(cpu, sor2_00f496_direction8, 18u, &cycles);
            if (cpu->faulted) return 0u;
            if (carry(cpu)) {
                cycles += 10u;
                to = TO_STOP;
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
                nat_set_ccr(cpu, x_of(cpu) | nat_ccr_nz16(dir));
            }
            nat_w16(cpu, obj + 0xD2u, dir);
            cycles += 12u;
            if (target == AIM) {
                to = TO_CHECK;
            } else {
                cycles += 10u; /* BRA */
                to = TO_WALK;
            }
            break;
        }
        case RANGE: {
            const uint16_t count = nat_r16(cpu, obj + 0xD0u);
            const uint16_t left = (uint16_t)(count - 1u);
            nat_w16(cpu, obj + 0xD0u, left);
            ccr = nat_ccr_sub16(count, 1u);
            cycles += 16u;
            if ((left & 0x8000u) != 0u) return rest_from(cpu, RANGE_COUNT, sp, ccr, cycles);
            nat_set_ccr(cpu, ccr);
            cpu->a[7] = sp;
            return cycles + 10u; /* BPL.W; then RTS */
        }
        default:
            return rest_from(cpu, target, sp, ccr, cycles);
        }
    }

    if (to == TO_STOP) {
        /* $016644: ANDI.W #1,+$0E; ORI.W #0,+$0E; MOVE.L #0,+$44; MOVE.L #0,+$40 */
        const uint16_t facing = (uint16_t)(nat_r16(cpu, obj + 0x0Eu) & 1u);
        nat_w16(cpu, obj + 0x0Eu, facing);
        nat_w16(cpu, obj + 0x0Eu, facing);
        nat_w32(cpu, obj + 0x44u, 0u);
        nat_w32(cpu, obj + 0x40u, 0u);
        nat_set_ccr(cpu, x_of(cpu) | NAT_Z);
        cycles += 20u + 20u + 24u + 24u;
        to = TO_COUNT;
    } else if (to == TO_CHECK) {
        /* $0166BE: decide anew when the target is attacking and near */
        const uint8_t target_flags = nat_r8(cpu, cpu->a[0] + 0x49u);
        cycles += 16u;
        if ((target_flags & 0x80u) == 0u) {
            nat_set_ccr(cpu, (nat_ccr(cpu) & ~NAT_Z) | NAT_Z);
            cycles += 10u;
        } else {
            const uint16_t d2 = nat_dw(cpu, 2u);
            const uint16_t d3 = nat_dw(cpu, 3u);
            const uint16_t sum = (uint16_t)(d2 + d3);
            const unsigned x = nat_ccr_add16(d2, d3) & NAT_X;
            cpu->d[0] = nat_with_w(cpu->d[0], sum);
            ccr = x | nat_ccr_cmp16(sum, 0x16u);
            cycles += 12u + 4u + 4u + 8u;
            if (sum < 0x16u) return rest_from(cpu, CHECK_SUM, sp, ccr, cycles);
            cycles += 12u + 10u; /* BCS.W, BTST #2,D1 */
            ccr = (ccr & ~NAT_Z) | ((cpu->d[1] & 4u) == 0u ? NAT_Z : 0u);
            if ((cpu->d[1] & 4u) == 0u) {
                cycles += 10u;
            } else {
                ccr = x | nat_ccr_cmp16(d3, 6u);
                cycles += 12u + 8u;
                if (d3 > 6u) {
                    cycles += 10u;
                } else {
                    ccr = x | nat_ccr_cmp16(d2, 0xA0u);
                    cycles += 12u + 8u;
                    if (d2 < 0xA0u) return rest_from(cpu, CHECK_FAR, sp, ccr, cycles);
                    cycles += 12u;
                }
            }
            nat_set_ccr(cpu, ccr);
        }
        to = TO_WALK;
    }
    if (to == TO_WALK) {
        /* $0166EC: MOVE.W #4,D3; BSR $00EFA0; BRA */
        cpu->d[3] = nat_with_w(cpu->d[3], 4u);
        nat_set_ccr(cpu, x_of(cpu));
        cycles += 8u;
        call(cpu, sor2_00efa0_walk_step, 18u, &cycles);
        if (cpu->faulted) return 0u;
        cycles += 10u;
    }
    /* $016660: SUBQ.W #1,+$D0; BMI.W $016722; RTS */
    const uint16_t count = nat_r16(cpu, obj + 0xD0u);
    const uint16_t left = (uint16_t)(count - 1u);
    nat_w16(cpu, obj + 0xD0u, left);
    ccr = nat_ccr_sub16(count, 1u);
    cycles += 16u;
    if ((left & 0x8000u) != 0u || forced(cpu, 1u)) return rest_from(cpu, COUNT_BMI, sp, ccr, cycles);
    nat_set_ccr(cpu, ccr);
    cpu->a[7] = sp;
    return cycles + 12u; /* BMI.W not taken */
}
