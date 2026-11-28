/*
 * $00DE6A-$00DF6C: run the section's object scripts for one frame (task
 * 11, EXP-0050 batch 5). Called once a frame from $00DD8A (natively, as C).
 *
 * Nothing happens while the byte $FFFC4A is nonzero. When the section
 * $FFFC44 differs from the one last seen ($FFFCCE: twice on the route) the
 * routine reads the new section's script header ($00DE7E), whose commands
 * may wait for the next frame ($00F6D0 calls the frame end $001A18, which
 * waits for the vertical blank): that case is handed back at entry
 * (nat_decline), before anything changes, so the original runs as a real
 * call. ($00DD8A, the one caller that calls it from C, hands itself back
 * first in that case (EXP-0059), since 68000 code run inside its call
 * cannot wait for a frame.)
 * Otherwise it runs the placement script from $FFFCCA ($00E21A) and the
 * two enemy scripts from $FFFCD2 and $FFFCD6 ($00DF6E), each with A4 the
 * script position, stored back afterwards; then counts the objects in use
 * at $FFF100 ($00E508). All three are native routines, called as C. When
 * none is in use (27 times on the route) the check for the section's end
 * ($00DF02) runs as 68000 code (nat_tail).
 *
 * Registers left as the original leaves them: A4 = the second enemy
 * script's position, D0 = the count, the rest as the callees leave them.
 *
 * Condition codes: from TST.B $FFFC4A (nonzero) or TST.W D0, X from the
 * callees.
 *
 * Cycles: the original's per path, callees included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    ENTRY = 0x0000DE6Au,
    SECTION_END = 0x0000DF02u, /* no object in use */
    PAUSED = 0xFFFFFC4Au,
    SECTION = 0xFFFFFC44u,
    LAST_SECTION = 0xFFFFFCCEu,
    PLACE_AT = 0xFFFFFCCAu,
    ENEMY_A_AT = 0xFFFFFCD2u,
    ENEMY_B_AT = 0xFFFFFCD6u,
};

/* MOVEA.L at,A4; BSR; the script (native, its time passed to the bus
 * first, in case it runs 68000 code, which then runs at the original's
 * depth: A7 below our return address slot); MOVE.L A4,at. */
static uint32_t run_script(m68k_t *cpu, uint32_t at, uint32_t (*script)(m68k_t *), uint32_t cycles) {
    const uint32_t sp = cpu->a[7];
    cpu->a[4] = nat_r32(cpu, at);
    nat_spend(cpu, cycles + 16u + 18u);
    cpu->a[7] = sp - 4u;
    cycles = script(cpu) + 16u;
    if (cpu->faulted) return 0u;
    cpu->a[7] = sp;
    nat_w32(cpu, at, cpu->a[4]);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz32(cpu->a[4]));
    return cycles + 16u;
}

uint32_t sor2_00de6a_run_scripts(m68k_t *cpu) {
    const uint8_t paused = nat_r8(cpu, PAUSED);
    if (paused != 0u) {
        nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz8(paused));
        return 12u + 10u; /* TST.B, BNE.W */
    }
    const uint16_t section = nat_r16(cpu, SECTION);
    const uint16_t last = nat_r16(cpu, LAST_SECTION);
    if (section != last) return nat_decline(cpu, ENTRY);
    cpu->d[0] = nat_with_w(cpu->d[0], section);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z); /* CMP.W of equal words */
    /* TST.B, BNE.W not taken, MOVE.W, CMP.W, BEQ.W */
    uint32_t cycles = 12u + 12u + 12u + 12u + 10u;
    cycles = run_script(cpu, PLACE_AT, sor2_00e21a_place_script, cycles);
    if (cpu->faulted) return 0u;
    cycles = run_script(cpu, ENEMY_A_AT, sor2_00df6e_enemy_script, cycles);
    if (cpu->faulted) return 0u;
    cycles = run_script(cpu, ENEMY_B_AT, sor2_00df6e_enemy_script, cycles);
    if (cpu->faulted) return 0u;
    cycles += 18u + sor2_00e508_count_group(cpu) + 16u; /* BSR, body, RTS */
    const uint16_t count = nat_dw(cpu, 0u);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | nat_ccr_nz16(count));
    cycles += 4u; /* TST.W */
    if (count != 0u) return cycles + 10u; /* BNE.W */
    cycles += 12u; /* BNE.W not taken */
    nat_tail(cpu, SECTION_END, &cycles);
    return cpu->faulted ? 0u : cycles;
}
