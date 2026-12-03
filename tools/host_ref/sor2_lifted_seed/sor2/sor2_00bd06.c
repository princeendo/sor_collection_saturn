/*
 * $00BD06: the player's state handler while standing or walking (task 12,
 * EXP-0051). Reached from $00B4CC's handler tables (JSR (A0); native, so
 * $00B4CC calls it as C) with A2 the player and D7.W its buttons.
 *
 * The original:
 *  - $00541A and $00552C (hit, held: their taken paths drop this
 *    handler's return address);
 *  - counts the byte +$9E down when nonzero, else clears the word +$9C;
 *    keeps bit 0 of +$0E (the facing; animation 0);
 *  - goes elsewhere (never on the route, or rarely) for: both buttons of
 *    $3000 and one of $0030 (D7 & $3030 above $3000); +$59 set (a sound
 *    request, $00BD90); button bit 5; +$48 bit 4 with button bit 4 or set
 *    6; button bit 4 ($00BF4E, the attack);
 *  - $00ADB0: when +$5E is zero, +$80 above 8 and button bit 6 is pressed
 *    it starts a jump (never on the route), else returns;
 *  - the walk: D3 = the speed for the set +$0C from the words at $00C0EA,
 *    times 256, D4 = half of it. With button bit 11 (right): facing right
 *    (+$AE cleared when bit 0 of +$0F was clear), animation bit 0 set;
 *    unless +$9E is nonzero, the X speed +$40 += D3, animation 3, and
 *    $0052B4 (native, as C) looks for an object to grab. Buttons 10, 9, 8
 *    (left, up, down) never on the route.
 *
 * Hand-overs:
 *  - at entry, before anything changes (nat_decline): +$49 bit 2 ($00541A
 *    taken) or bits 4-5 ($00552C taken);
 *  - later, the rest as 68000 code from the branch that leaves the code
 *    written here, registers, condition codes and stack as the original
 *    has them there (nat_resume): $00BD34, $00BD8E, $00BDB4, $00BE12,
 *    $00BEAE, $00BF4A, $00C086, $00C0B8, $00C0D2 (the cases above), and
 *    $00C03C (the BSR to $00ADB0) when $00ADB0 would start a jump.
 *  With SOR2_FORCE (replay check) it also resumes, by the frame counter
 *  $FFFC11, at $00BF46 or $00C03C.
 *
 * Stack: nothing of its own below its return address slot (A7 - 4 at the
 * hook); the routines it calls run at the original's depth.
 *
 * Registers left as the original leaves them: D0.W the set (+$0C), D3 the
 * speed * 256, D4 half of it, A0 = $00C0EA, and what $0052B4 leaves.
 *
 * Condition codes: from the last BTST of a button or TST.B +$9E.
 *
 * Cycles: the original's instruction times summed per path, callees
 * included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000BD06u,
    FRAME = 0xFFFFFC11u,
    SPEEDS = 0x0000C0EAu,
    BOTH_BUTTONS = 0x0000BD34u, /* BLS: D7 & $3030 above $3000 goes on */
    SOUND = 0x0000BD8Eu,        /* BEQ: +$59 set goes on */
    BUTTON5 = 0x0000BDB4u,
    BUTTON4_HELD = 0x0000BE12u,
    SET6_HELD = 0x0000BEAEu,
    BUTTON4 = 0x0000BF4Au,      /* BEQ.W: button 4, the attack */
    BUTTON4_TEST = 0x0000BF46u,
    WALK = 0x0000C03Cu,         /* BSR $00ADB0 */
    BUTTON10 = 0x0000C086u,
    BUTTON9 = 0x0000C0B8u,
    BUTTON8 = 0x0000C0D2u,
};

static unsigned x_of(const m68k_t *cpu) {
    return nat_ccr(cpu) & NAT_X;
}

/* BTST: Z set when the bit is clear, the other flags kept. */
static unsigned btst(unsigned ccr, uint32_t value, uint32_t bit) {
    return (ccr & ~NAT_Z) | ((value & bit) == 0u ? NAT_Z : 0u);
}

/* The rest as 68000 code from `pc`, CCR `ccr`. */
static uint32_t rest_from(m68k_t *cpu, uint32_t pc, uint32_t sp, unsigned ccr, uint32_t cycles) {
    nat_set_ccr(cpu, ccr);
    nat_resume(cpu, pc, sp, &cycles);
    return cpu->faulted ? 0u : cycles;
}

static bool forced(m68k_t *cpu, unsigned k) {
    return SOR2_FORCE && nat_r8(cpu, FRAME) % 3u == k;
}

uint32_t sor2_00bd06_player_walk(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    const uint32_t obj = cpu->a[2];
    if ((nat_r8(cpu, obj + 0x49u) & 0x34u) != 0u) return nat_decline(cpu, ENTRY);
    uint32_t cycles = 18u; /* BSR $00541A */
    cpu->a[7] = sp - 4u;   /* our return address slot */
    nat_spend(cpu, cycles);
    cycles = sor2_00541a_hit_check(cpu) + 16u;
    if (cpu->faulted) return 0u;
    nat_spend(cpu, cycles + 18u);
    cycles = sor2_00552c_grab_check(cpu) + 16u;
    if (cpu->faulted) return 0u;
    unsigned ccr;

    /* TST.B +$9E: count it down, or clear +$9C */
    const uint8_t timer = nat_r8(cpu, obj + 0x9Eu);
    cycles += 12u;
    if (timer == 0u) {
        nat_w16(cpu, obj + 0x9Cu, 0u);
        cycles += 10u + 16u;
    } else {
        nat_w8(cpu, obj + 0x9Eu, (uint8_t)(timer - 1u));
        cycles += 8u + 16u + 10u;
    }
    ccr = timer == 0u ? x_of(cpu) : nat_ccr_sub8(timer, 1u);
    /* ANDI.W #1,+$0E; ORI.W #0,+$0E */
    const uint16_t facing = (uint16_t)(nat_r16(cpu, obj + 0x0Eu) & 1u);
    nat_w16(cpu, obj + 0x0Eu, facing);
    nat_w16(cpu, obj + 0x0Eu, facing);
    cycles += 20u + 20u;
    /* MOVE.W D7,D0; ANDI.W #$3030,D0; CMPI.W #$3000,D0; BLS */
    uint32_t buttons = cpu->d[7];
    const uint16_t pair = (uint16_t)(buttons & 0x3030u);
    cpu->d[0] = nat_with_w(cpu->d[0], pair);
    ccr = (ccr & NAT_X) | nat_ccr_cmp16(pair, 0x3000u);
    cycles += 4u + 8u + 8u;
    if (pair > 0x3000u) return rest_from(cpu, BOTH_BUTTONS, sp, ccr, cycles);
    cycles += 10u;
    /* TST.B +$59; BEQ */
    const uint8_t request = nat_r8(cpu, obj + 0x59u);
    ccr = (ccr & NAT_X) | nat_ccr_nz8(request);
    cycles += 12u;
    if (request != 0u) return rest_from(cpu, SOUND, sp, ccr, cycles);
    cycles += 10u;
    /* BTST #5,D7; BEQ */
    ccr = btst(ccr, buttons, 0x20u);
    cycles += 10u;
    if ((buttons & 0x20u) != 0u) return rest_from(cpu, BUTTON5, sp, ccr, cycles);
    cycles += 10u;
    /* BTST #4,+$48; BEQ.W $00BF46 */
    ccr = btst(ccr, nat_r8(cpu, obj + 0x48u), 0x10u);
    cycles += 16u;
    if ((ccr & NAT_Z) != 0u) {
        cycles += 10u;
    } else {
        ccr = btst(ccr, buttons, 0x10u);
        cycles += 12u + 10u;
        if ((buttons & 0x10u) != 0u) return rest_from(cpu, BUTTON4_HELD, sp, ccr, cycles);
        const uint16_t set = nat_r16(cpu, obj + 0x0Cu);
        ccr = (ccr & NAT_X) | nat_ccr_cmp16(set, 6u);
        cycles += 10u + 16u;
        if (set == 6u) return rest_from(cpu, SET6_HELD, sp, ccr, cycles);
        cycles += 10u;
    }
    if (forced(cpu, 0u)) return rest_from(cpu, BUTTON4_TEST, sp, ccr, cycles);
    /* $00BF46: BTST #4,D7; BEQ.W */
    ccr = btst(ccr, buttons, 0x10u);
    cycles += 10u;
    if ((buttons & 0x10u) != 0u) return rest_from(cpu, BUTTON4, sp, ccr, cycles);
    cycles += 10u;

    /* $00C03C: BSR $00ADB0 (written here) */
    const uint16_t landing = nat_r16(cpu, obj + 0x5Eu);
    const uint16_t height = nat_r16(cpu, obj + 0x80u);
    if ((landing == 0u && height > 8u && (buttons & 0x40u) != 0u) || forced(cpu, 1u)) {
        return rest_from(cpu, WALK, sp, ccr, cycles);
    }
    ccr = (ccr & NAT_X) | nat_ccr_nz16(landing);
    cycles += 18u + 12u;
    if (landing != 0u) {
        cycles += 10u + 16u;
    } else {
        ccr = (ccr & NAT_X) | nat_ccr_cmp16(height, 8u);
        cycles += 8u + 16u;
        if (height > 8u) {
            ccr = btst(ccr, buttons, 0x40u);
            cycles += 10u + 10u + 10u + 16u;
        } else {
            cycles += 8u + 16u;
        }
    }

    /* MOVEQ #0,D3; MOVE.W +$0C,D0; LEA $00C0EA,A0; MOVE.W 0(A0,D0.W),D3;
       ASL.L #8,D3; MOVE.L D3,D4; LSR.L #1,D4 */
    const uint16_t set = nat_r16(cpu, obj + 0x0Cu);
    cpu->d[0] = nat_with_w(cpu->d[0], set);
    cpu->a[0] = SPEEDS;
    const uint32_t speed = (uint32_t)nat_r16(cpu, SPEEDS + nat_sx16(set)) << 8;
    cpu->d[3] = speed;
    cpu->d[4] = speed >> 1;
    /* LSR.L #1: X and C the bit out (bit 0 of speed: 0), N clear, Z, V clear */
    ccr = ((speed & 1u) != 0u ? (NAT_X | NAT_C) : 0u) | (cpu->d[4] == 0u ? NAT_Z : 0u);
    cycles += 4u + 12u + 8u + 14u + 24u + 4u + 10u;
    /* BTST #11,D7; BEQ */
    ccr = btst(ccr, buttons, 0x800u);
    cycles += 10u;
    if ((buttons & 0x800u) == 0u) {
        cycles += 10u;
    } else {
        cycles += 8u + 16u; /* BTST #0,+$0F */
        if ((nat_r8(cpu, obj + 0x0Fu) & 1u) != 0u) {
            cycles += 10u;
        } else {
            nat_w16(cpu, obj + 0xAEu, 0u);
            cycles += 8u + 16u;
        }
        const uint16_t anim = (uint16_t)(nat_r16(cpu, obj + 0x0Eu) | 1u);
        nat_w16(cpu, obj + 0x0Eu, anim);
        const uint8_t still = nat_r8(cpu, obj + 0x9Eu);
        ccr = (ccr & NAT_X) | nat_ccr_nz8(still);
        cycles += 20u + 12u;
        if (still != 0u) {
            nat_set_ccr(cpu, ccr);
            cpu->a[7] = sp;
            return cycles + 10u; /* BNE.W $00C0E8; RTS */
        }
        /* ADD.L D3,+$40; MOVE.W #3,+$0E; BSR $0052B4 */
        const uint32_t x_speed = nat_r32(cpu, obj + 0x40u);
        const uint32_t sum = x_speed + speed;
        nat_w32(cpu, obj + 0x40u, sum);
        nat_w16(cpu, obj + 0x0Eu, 3u);
        const unsigned x = sum < x_speed ? NAT_X : 0u;
        nat_set_ccr(cpu, x);
        cycles += 12u + 24u + 16u + 18u;
        nat_spend(cpu, cycles);
        cycles = sor2_0052b4_find_grab(cpu) + 16u;
        if (cpu->faulted) return 0u;
        ccr = nat_ccr(cpu);
        buttons = cpu->d[7];
    }
    /* $00C082: BTST #10,D7; BEQ */
    ccr = btst(ccr, buttons, 0x400u);
    cycles += 10u;
    if ((buttons & 0x400u) != 0u) return rest_from(cpu, BUTTON10, sp, ccr, cycles);
    cycles += 10u;
    /* TST.B +$9E; BNE $00C0E8 */
    const uint8_t still = nat_r8(cpu, obj + 0x9Eu);
    ccr = (ccr & NAT_X) | nat_ccr_nz8(still);
    cycles += 12u;
    if (still != 0u) {
        nat_set_ccr(cpu, ccr);
        cpu->a[7] = sp;
        return cycles + 10u;
    }
    cycles += 8u;
    /* BTST #9,D7; BEQ; BTST #8,D7; BEQ */
    ccr = btst(ccr, buttons, 0x200u);
    cycles += 10u;
    if ((buttons & 0x200u) != 0u) return rest_from(cpu, BUTTON9, sp, ccr, cycles);
    ccr = btst(ccr, buttons, 0x100u);
    cycles += 10u + 10u;
    if ((buttons & 0x100u) != 0u) return rest_from(cpu, BUTTON8, sp, ccr, cycles);
    nat_set_ccr(cpu, ccr);
    cpu->a[7] = sp;
    return cycles + 10u;
}
