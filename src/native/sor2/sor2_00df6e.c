/*
 * $00DF6E-$00E216: one of the section's two enemy scripts (task 11,
 * EXP-0050 batch 5). Called twice a frame from $00DE6A with A4 = the
 * script position ($FFFCD2, then $FFFCD6).
 *
 * While the delay $FFFCD0 is positive it is counted down and nothing else
 * happens. Otherwise, for each 24-byte record from A4 (an $FF byte ends the
 * script): byte +1 is its section; a record for a later section than
 * $FFFC44 ends the routine (it waits), one for an earlier section is
 * skipped. For the current section, byte +2 holds the number of players
 * the record needs (bits 4-7, doubled; one less player present, $00E610
 * and $00E624, lowers the count by 2) and its trigger (bits 0-2): a record
 * that needs more than $FFFC6A is skipped; otherwise, unless $FFFCD0 is
 * negative (the routine ends), trigger 1 waits for a player to the right
 * of +$06 (player 1's X $FFEF20, else player 2) and trigger 2 for the
 * camera ($FFFC3C, with +$06's high byte) and a count of objects in use
 * ($00E508, native, as C) at most +$06's low byte.
 *
 * Paths written as C: the delay, the section search, the player count,
 * triggers 1 and 2 while they wait. A record that fires (spawns an
 * object, $00E05C), trigger 0 ($00DFEE) and paths that never ran on the
 * route (both players needed and present $00DFB4, a third trigger
 * $00DFDA, trigger 1 with player 1 present and player 2 not $00E018,
 * trigger 2 with +$06 below 7 $00E050) continue as 68000 code from there
 * (nat_tail), which runs the rest of the routine.
 *
 * $00E610 / $00E624 (player 1 / player 2 in play: +$00 of $FFEF00 /
 * $FFF000 nonzero and below $32, carry clear) are written in line.
 *
 * Registers left as the original leaves them: A4 = the record that waits
 * (or the $FF); D0, D1, D3 and, through $00E508, D2 and A1 as the path
 * leaves them.
 *
 * Condition codes: from the last instruction that wrote them on the path
 * (SUBQ.W of the delay; CMPI.B #$FF; CMP.B of the section; TST.W $FFFCD0;
 * the carry from $00E624; CMP.W D3,D0), X from the last shift, SUBQ or the
 * callees.
 *
 * Cycles: the original's per path, callees included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    SPAWN = 0x0000E05Cu,          /* the record fires */
    TRIGGER0 = 0x0000DFEEu,       /* ran 3 times */
    BOTH_PLAYERS = 0x0000DFB4u,   /* never ran */
    TRIGGER3 = 0x0000DFDAu,       /* never ran */
    PLAYER2_ONLY = 0x0000E018u,   /* never ran */
    LOW_TRIGGER2 = 0x0000E050u,   /* never ran */
    DELAY = 0xFFFFFCD0u,
    SECTION = 0xFFFFFC44u,
    PLAYERS_ALLOWED = 0xFFFFFC6Au,
    CAMERA_LIMIT = 0xFFFFFC3Cu,
    PLAYER1 = 0xFFFFEF00u,
    PLAYER2 = 0xFFFFF000u,
    PLAYER1_X = 0xFFFFEF20u,
    RECORD = 24u,
};

/* CMP.B a - b: N Z V C, X untouched. */
static unsigned ccr_cmp8(uint8_t a, uint8_t b) {
    const uint8_t r = (uint8_t)(a - b);
    return nat_ccr_nz8(r) | ((((a ^ b) & (a ^ r)) & 0x80u) ? NAT_V : 0u) | (b > a ? NAT_C : 0u);
}

/*
 * $00E610 / $00E624: is the player at `obj` in play? The CCR it leaves
 * (carry set when not); its cycles with the BSR and RTS added to *cycles.
 */
static unsigned player_absent(m68k_t *cpu, uint32_t obj, unsigned x, uint32_t *cycles) {
    const uint16_t state = nat_r16(cpu, obj);
    *cycles += 18u + 12u; /* BSR, TST.W */
    if (state == 0u) {
        *cycles += 10u + 20u + 16u; /* BEQ, ORI #1,CCR, RTS */
        return x | NAT_Z | NAT_C;
    }
    const unsigned ccr = x | nat_ccr_cmp16(state, 0x32u);
    *cycles += 8u + 16u; /* BEQ not taken, CMPI.W */
    if (state >= 0x32u) {
        *cycles += 10u + 20u + 16u; /* BCC, ORI #1,CCR, RTS */
        return ccr | NAT_C;
    }
    *cycles += 8u + 20u + 16u; /* BCC not taken, ANDI #$FE,CCR, RTS */
    return ccr & ~NAT_C;
}

/* The rest as 68000 code from `pc`. */
static uint32_t rest_from(m68k_t *cpu, uint32_t pc, unsigned ccr, uint32_t cycles) {
    nat_set_ccr(cpu, ccr);
    nat_tail(cpu, pc, &cycles);
    return cpu->faulted ? 0u : cycles;
}

uint32_t sor2_00df6e_enemy_script(m68k_t *cpu) {
    unsigned ccr = nat_ccr(cpu);
    uint32_t cycles = 0u;
    for (;;) {
        const uint16_t delay = nat_r16(cpu, DELAY);
        ccr = (ccr & NAT_X) | nat_ccr_nz16(delay);
        cycles += 12u; /* TST.W */
        if ((int16_t)delay > 0) {
            nat_w16(cpu, DELAY, (uint16_t)(delay - 1u));
            nat_set_ccr(cpu, nat_ccr_sub16(delay, 1u));
            return cycles + 8u + 16u + 10u; /* BLE not taken, SUBQ.W, BRA; RTS */
        }
        cycles += 10u; /* BLE */
        const uint32_t rec = cpu->a[4];
        const uint8_t head = nat_r8(cpu, rec);
        ccr = (ccr & NAT_X) | ccr_cmp8(head, 0xFFu);
        cycles += 12u; /* CMPI.B */
        if (head == 0xFFu) {
            nat_set_ccr(cpu, ccr);
            return cycles + 10u; /* BEQ.W; RTS */
        }
        const uint16_t section = nat_r16(cpu, SECTION);
        const uint8_t rec_section = nat_r8(cpu, rec + 1u);
        cpu->d[0] = nat_with_w(cpu->d[0], section);
        ccr = (ccr & NAT_X) | ccr_cmp8((uint8_t)section, rec_section);
        cycles += 12u + 12u + 12u; /* BEQ.W not taken, MOVE.W, CMP.B */
        if ((uint8_t)section != rec_section) {
            cycles += 12u; /* BEQ.W not taken */
            if ((uint8_t)section < rec_section) {
                nat_set_ccr(cpu, ccr);
                return cycles + 10u; /* BCS.W; RTS */
            }
            cycles += 12u; /* BCS.W not taken */
            goto skip;
        }
        {
            /* $00DF9A: the current section. */
            cycles += 10u; /* BEQ.W */
            const uint8_t kind = nat_r8(cpu, rec + 2u);
            cpu->d[0] = nat_with_w(cpu->d[0], kind); /* CLR.W, MOVE.B */
            uint16_t need = (uint16_t)((kind >> 4) << 1);
            cpu->d[1] = nat_with_w(cpu->d[1], need);
            /* LSR.W #4 leaves X = C = bit 3 of the kind, LSL.W #1 = bit 15 (0) */
            ccr = nat_ccr_nz16(need);
            cycles += 4u + 12u + 4u + 14u + 8u; /* CLR.W, MOVE.B, MOVE.W, LSR.W, LSL.W */
            if (need == 0u) {
                cycles += 10u; /* BEQ */
            } else {
                cycles += 8u; /* BEQ not taken */
                ccr = player_absent(cpu, PLAYER1, ccr & NAT_X, &cycles);
                if ((ccr & NAT_C) != 0u) {
                    cycles += 10u; /* BCS */
                } else {
                    cycles += 8u; /* BCS not taken */
                    ccr = player_absent(cpu, PLAYER2, ccr & NAT_X, &cycles);
                    if ((ccr & NAT_C) == 0u) return rest_from(cpu, BOTH_PLAYERS, ccr, cycles + 8u);
                    cycles += 10u; /* BCS */
                }
            }
            const uint16_t allowed = nat_r16(cpu, PLAYERS_ALLOWED);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(need, allowed);
            cycles += 12u; /* CMP.W */
            if (need > allowed) {
                cycles += 10u; /* BHI.W */
                goto skip;
            }
            const uint8_t trigger = (uint8_t)(kind & 7u);
            cpu->d[0] = nat_with_b(cpu->d[0], trigger);
            ccr = (ccr & NAT_X) | nat_ccr_nz8(trigger);
            cycles += 12u + 8u; /* BHI.W not taken, ANDI.B */
            if (trigger == 0u) return rest_from(cpu, TRIGGER0, ccr, cycles + 10u);
            const uint16_t delay_now = nat_r16(cpu, DELAY);
            ccr = (ccr & NAT_X) | nat_ccr_nz16(delay_now);
            cycles += 12u + 12u; /* BEQ.W not taken, TST.W */
            if ((delay_now & 0x8000u) != 0u) {
                nat_set_ccr(cpu, ccr);
                return cycles + 10u; /* BMI.W; RTS */
            }
            cycles += 12u + 4u; /* BMI.W not taken, SUBQ.B */
            if (trigger == 1u) {
                cpu->d[0] = nat_with_b(cpu->d[0], 0u); /* SUBQ.B */
                cycles += 10u; /* BEQ.W */
                /* $00DFFE: wait for a player right of +$06. */
                const uint16_t edge = nat_r16(cpu, rec + 6u);
                cpu->d[0] = nat_with_w(cpu->d[0], edge);
                cycles += 12u; /* MOVE.W */
                ccr = player_absent(cpu, PLAYER1, nat_ccr_sub8(1u, 1u) & NAT_X, &cycles);
                if ((ccr & NAT_C) == 0u) {
                    const uint16_t player_x = nat_r16(cpu, PLAYER1_X);
                    ccr = (ccr & NAT_X) | nat_ccr_cmp16(edge, player_x);
                    cycles += 8u + 12u; /* BCS not taken, CMP.W */
                    if (edge < player_x) return rest_from(cpu, SPAWN, ccr, cycles + 10u);
                    cycles += 12u; /* BCS.W not taken */
                } else {
                    cycles += 10u; /* BCS */
                }
                ccr = player_absent(cpu, PLAYER2, ccr & NAT_X, &cycles);
                if ((ccr & NAT_C) == 0u) return rest_from(cpu, PLAYER2_ONLY, ccr, cycles + 12u);
                nat_set_ccr(cpu, ccr);
                return cycles + 10u; /* BCS.W; RTS */
            }
            cpu->d[0] = nat_with_b(cpu->d[0], (uint8_t)(trigger - 2u));
            cycles += 12u + 4u; /* BEQ.W not taken, SUBQ.B */
            if (trigger != 2u) {
                return rest_from(cpu, TRIGGER3, nat_ccr_sub8((uint8_t)(trigger - 1u), 1u), cycles + 12u);
            }
            cycles += 10u; /* BEQ.W */
            /* $00E024: wait for the camera and for room. */
            const uint16_t arg = nat_r16(cpu, rec + 6u);
            cpu->d[1] = nat_with_w(cpu->d[1], arg);
            ccr = (nat_ccr_sub8(2u, 1u) & NAT_X) | nat_ccr_cmp16(arg, 7u);
            cycles += 12u + 8u; /* MOVE.W, CMPI.W */
            if (arg < 7u) return rest_from(cpu, LOW_TRIGGER2, ccr, cycles + 10u);
            const uint16_t camera = (uint16_t)(arg & 0xFF00u);
            const uint16_t most = (uint16_t)(arg & 0x00FFu);
            cpu->d[1] = nat_with_w(cpu->d[1], camera);
            cpu->d[3] = nat_with_w(cpu->d[3], most);
            const uint16_t limit = nat_r16(cpu, CAMERA_LIMIT);
            ccr = (ccr & NAT_X) | nat_ccr_cmp16(camera, limit);
            cycles += 12u + 4u + 8u + 8u + 12u; /* BCS.W not taken, MOVE.W, ANDI.W, ANDI.W, CMP.W */
            if (camera >= limit) return rest_from(cpu, SPAWN, ccr, cycles + 10u);
            cycles += 12u + 18u; /* BCC.W not taken, BSR */
            nat_set_ccr(cpu, ccr);
            cycles += sor2_00e508_count_group(cpu) + 16u;
            const uint16_t count = nat_dw(cpu, 0u);
            ccr = (nat_ccr(cpu) & NAT_X) | nat_ccr_cmp16(count, most);
            cycles += 4u; /* CMP.W */
            if (count <= most) return rest_from(cpu, SPAWN, ccr, cycles + 10u);
            nat_set_ccr(cpu, ccr);
            return cycles + 12u + 10u; /* BLS.W not taken, BRA; RTS */
        }
    skip:
        cpu->a[4] += RECORD;
        cycles += 8u + 10u; /* LEA, BRA */
    }
}
