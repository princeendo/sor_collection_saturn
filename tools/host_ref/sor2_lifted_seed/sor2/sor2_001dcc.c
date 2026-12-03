/*
 * $001DCC-$001EA4: keep a player's view of the enemy it is fighting up to
 * date (task 11, EXP-0050 batch 5): the enemy's life bar in the player's
 * half of the status bar. Called from $001DAE for each player.
 *
 * Inputs: A3 the player ($FFEF00 or $FFF000), D1 the VDP write command
 * and D2.W the tile of its bar (both used by the drawing code only).
 *
 * Nothing happens for a player whose +$00 is $34 or more. The enemy is
 * the long at +$86 (the object it holds), else +$8A (the object holding
 * it), else nothing happens. Then:
 *  - a link at or below $FFFFF000, an enemy no longer in use, or (once a
 *    bar is up) the end of the bar's time: the bar is cleared ($001E1C,
 *    $001E24);
 *  - a new enemy (+$AA), a change in its life (+$80 against +$A8), or no
 *    bar up yet (+$A7 zero): the bar is drawn ($001E2E);
 *  - while the player is held or holds (bits 4 and 5 of +$49) the bar's
 *    time +$9A is set to $B4, else counted down.
 * The clearing and drawing write to the VDP: when the routine would take
 * them (about 1 call in 40 on the route) it hands itself back at entry
 * (nat_decline), before anything changes, so the original runs as a real
 * call. (Run inside the native call as 68000 code instead, nat_tail, the
 * drawing made the translated run's frame timing differ from the
 * interpreter's: EXP-0050 batch 5.) sor2_001dcc_needs_vdp tells which.
 *
 * Registers left as the original leaves them: D0 the enemy link, then
 * its +$80 word, then the +$49 bits; A2 the enemy.
 *
 * Condition codes: from the last instruction that wrote them (CMPI.W,
 * MOVE.L, MOVE.B #$B4, SUBQ.B), X from SUBQ.B or as on entry.
 *
 * Cycles: the original's per path.
 */
#include "../native.h"
#include "sor2.h"

enum { ENTRY = 0x00001DCCu };

/* +$86, else +$8A of the player: its enemy, or 0. */
static uint32_t enemy_of(m68k_t *cpu, uint32_t player) {
    const uint32_t held = nat_r32(cpu, player + 0x86u);
    return held != 0u ? held : nat_r32(cpu, player + 0x8Au);
}

bool sor2_001dcc_needs_vdp(m68k_t *cpu, uint32_t player) {
    if (nat_r16(cpu, player) >= 0x34u) return false;
    const uint32_t enemy = enemy_of(cpu, player);
    if (enemy == 0u) return false;
    if (enemy <= 0xFFFFF000u || nat_r16(cpu, enemy) == 0u) return true; /* clear */
    if (enemy != nat_r32(cpu, player + 0xAAu)) return true;              /* draw */
    if (nat_r16(cpu, enemy + 0x80u) != nat_r16(cpu, enemy + 0xA8u)) return true;
    if ((nat_r8(cpu, player + 0x49u) & 0x30u) != 0u) return false;
    if (nat_r8(cpu, player + 0xA7u) == 0u) return true;    /* draw */
    return nat_r8(cpu, player + 0x9Au) == 1u;              /* time up: clear */
}

uint32_t sor2_001dcc_life_bar(m68k_t *cpu) {
    const uint32_t player = cpu->a[3];
    if (sor2_001dcc_needs_vdp(cpu, player)) return nat_decline(cpu, ENTRY);
    const unsigned x = nat_ccr(cpu) & NAT_X;
    const uint16_t state = nat_r16(cpu, player);
    uint32_t cycles = 16u; /* CMPI.W */
    if (state >= 0x34u) {
        nat_set_ccr(cpu, x | nat_ccr_cmp16(state, 0x34u));
        return cycles + 8u; /* BCS.S not taken; RTS */
    }
    cycles += 10u + 16u; /* BCS.S, MOVE.L */
    if (nat_r32(cpu, player + 0x86u) == 0u) cycles += 8u + 16u; /* BNE.S not taken, MOVE.L */
    const uint32_t enemy = enemy_of(cpu, player);
    cpu->d[0] = enemy;
    if (enemy == 0u) {
        nat_set_ccr(cpu, x | NAT_Z);
        return cycles + 8u; /* BNE.S not taken; RTS */
    }
    /* The enemy shown, its life unchanged. */
    cpu->a[2] = enemy;
    cpu->d[0] = nat_with_w(cpu->d[0], nat_r16(cpu, enemy + 0x80u));
    /* BNE.S, CMPI.L, BLS.S, MOVEA.L, TST.W, BEQ.S, CMPA.L, BNE.S, MOVE.W, CMP.W, BNE.S */
    cycles += 10u + 14u + 8u + 4u + 12u + 8u + 18u + 8u + 12u + 12u + 8u;
    const uint8_t holding = (uint8_t)(nat_r8(cpu, player + 0x49u) & 0x30u);
    cpu->d[0] = nat_with_b(cpu->d[0], holding);
    cycles += 12u + 8u; /* MOVE.B, ANDI.B */
    if (holding != 0u) {
        nat_w8(cpu, player + 0x9Au, 0xB4u);
        nat_set_ccr(cpu, x | NAT_N); /* MOVE.B #$B4 */
        return cycles + 10u + 16u;   /* BNE.W, MOVE.B; RTS */
    }
    /* A bar is up and its time not at its end: count it down. */
    const uint8_t time = nat_r8(cpu, player + 0x9Au);
    nat_w8(cpu, player + 0x9Au, (uint8_t)(time - 1u));
    nat_set_ccr(cpu, nat_ccr_sub8(time, 1u));
    /* BNE.W not taken, TST.B, BEQ.S not taken, SUBQ.B, BNE.S; RTS */
    return cycles + 12u + 12u + 8u + 16u + 10u;
}
